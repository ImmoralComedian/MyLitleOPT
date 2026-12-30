// Runs from a private temporary directory after the old launcher exits.
using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Collections;
using System.Collections.Generic;
using System.Diagnostics;
using System.Security.Cryptography;
using System.Threading;
using System.Windows.Forms;
using System.Web.Script.Serialization;
using Dict=System.Collections.Generic.Dictionary<string,object>;

class UpdateRunner {
    const string Id="MyLitleOPT.Stellaris.Windows";
    static readonly JavaScriptSerializer Json=new JavaScriptSerializer {MaxJsonLength=16777216};
    static readonly UTF8Encoding Utf8=new UTF8Encoding(false);
    static Dict Read(string p){return Json.Deserialize<Dict>(File.ReadAllText(p));}
    static void Need(bool ok,string why){if(!ok)throw new InvalidDataException(why);}
    static string Hash(string p){using(var f=File.OpenRead(p))using(var h=SHA256.Create())return BitConverter.ToString(h.ComputeHash(f)).Replace("-","").ToLowerInvariant();}
    static string Quote(string arg){var s=new StringBuilder("\"");int n=0;foreach(char c in arg){if(c=='\\'){n++;continue;}s.Append('\\',c=='"'?n*2+1:n);n=0;s.Append(c);}return s.Append('\\',n*2).Append('"').ToString();}
    static string Full(string p){return Path.GetFullPath(p).TrimEnd(Path.DirectorySeparatorChar);}
    static string Under(string root,string rel){
        Need(!String.IsNullOrEmpty(rel)&&!Path.IsPathRooted(rel)&&rel.Split('/').All(s=>s.Length>0&&s!="."&&s!=".."&&s.TrimEnd(' ','.')==s&&s.IndexOfAny(Path.GetInvalidFileNameChars())<0),"Invalid update path");
        string p=Path.GetFullPath(Path.Combine(root,rel.Replace('/',Path.DirectorySeparatorChar)));
        for(var d=new DirectoryInfo(p);d!=null;d=d.Parent){try{Need((File.GetAttributes(d.FullName)&FileAttributes.ReparsePoint)==0,"Linked update path");}catch(FileNotFoundException){}catch(DirectoryNotFoundException){}}
        return p;
    }
    static void Status(string profile,string state,Dict extra){
        extra["state"]=state;extra["utc"]=DateTime.UtcNow.ToString("o");
        string p=Under(profile,"mylitleopt_update.json"),tmp=Path.Combine(profile,".mlo-update-"+Guid.NewGuid().ToString("N")+".tmp");
        try{File.WriteAllText(tmp,Json.Serialize(extra),Utf8);if(File.Exists(p))File.Replace(tmp,p,null);else File.Move(tmp,p);}finally{if(File.Exists(tmp))File.Delete(tmp);}
    }
    static void WaitParents(Dict request){
        var deadline=DateTime.UtcNow.AddSeconds(90);
        foreach(Dict row in (IEnumerable)request["parents"]){
            int pid=Convert.ToInt32(row["pid"]);Need(pid!=Process.GetCurrentProcess().Id,"Invalid parent process");
            Process p;try{p=Process.GetProcessById(pid);}catch(ArgumentException){continue;}
            using(p){
                try{if(p.StartTime.ToUniversalTime().ToFileTimeUtc()!=Convert.ToInt64(row["created"]))continue;}
                catch(InvalidOperationException){continue;}
                int left=(int)(deadline-DateTime.UtcNow).TotalMilliseconds;
                Need(left>0&&p.WaitForExit(left),"Previous launcher did not exit; no files changed");
            }
        }
    }
    static Process Start(string exe,IEnumerable<string> args,string cwd){
        return Process.Start(new ProcessStartInfo(exe,String.Join(" ",args.Select(Quote))){WorkingDirectory=cwd,UseShellExecute=false,CreateNoWindow=true});
    }
    [STAThread] static int Main(string[] args){
        Dict request=null;string profile=null;bool quiet=args.Contains("--quiet"),locked=false;
        using(var mutex=new Mutex(false,@"Local\MyLitleOPT_Stellaris_Update"))try{
            Need(args.Length>=1,"Missing update request");request=Read(args[0]);
            Need((string)request["id"]==Id&&Convert.ToInt32(request["schema"])==1,"Unknown update request");
            string game=Full((string)request["game"]),source=Full((string)request["source"]);
            profile=Full((string)request["profile"]);Need(Directory.Exists(profile),"Missing game profile");
            string build=(string)request["build"];
            try{locked=mutex.WaitOne(0);}catch(AbandonedMutexException){locked=true;}
            Need(locked,"Another MyLitleOPT update is already running");
            File.WriteAllText(Under(AppDomain.CurrentDomain.BaseDirectory,"ready"),build,Utf8);
            WaitParents(request);
            var marker=Read(Under(source,"mylitleopt.package.json"));
            Need((string)marker["id"]==Id&&(string)marker["build"]==build,"Selected package changed; restart from Steam");
            var manifest=Read(Under(source,"release.json"));var files=(Dict)manifest["files"];
            Need((string)manifest["id"]==Id&&Convert.ToInt32(manifest["schema"])==1&&(string)manifest["build"]==build,"Update metadata changed");
            string installer=Under(AppDomain.CurrentDomain.BaseDirectory,"setup.exe");
            Need(Hash(installer)==(string)request["installer_sha256"]&&Hash(installer)==(string)files["MyLitleOPT-Setup.exe"],"Update installer changed");
            var previous=Read(Under(game,"MyLitleOPT/install-state.json"));
            Need((string)previous["build"]==(string)request["previous_build"] || (string)previous["build"]==build,"Installation changed during handoff; restart from Steam");
            Status(profile,"installing",new Dict{{"build",build},{"version",request["version"]}});
            using(var p=Start(installer,new[]{"install",source,game,"--yes"},game)){
                if(!p.WaitForExit(300000)){
                    p.Kill();p.WaitForExit(10000);
                    throw new TimeoutException("Setup timed out; run Install.cmd to recover its saved transaction before launching");
                }
                Need(p.ExitCode==0,"Component update failed; run Install.cmd from the downloaded mod folder");
            }
            var receipt=Read(Under(game,"MyLitleOPT/install-state.json"));
            Need((string)receipt["id"]==Id&&(string)receipt["build"]==build,"Installed build differs from requested update");
            foreach(var row in files)Need(Hash(Under(game,"MyLitleOPT/"+row.Key))==(string)row.Value,"Installed component differs: "+row.Key);
            Need((string)Read(Under(source,"mylitleopt.package.json"))["build"]==build,"Workshop changed after setup; restart from Steam");
            var launchArgs=((IEnumerable)request["args"]).Cast<string>().ToArray();
            Status(profile,"updated",new Dict{{"build",build},{"version",request["version"]},{"previous_build",request["previous_build"]}});
            using(var p=Start(Under(game,"MyLitleOPT/MyLitleOPT.exe"),launchArgs,game)){
                Status(profile,"launching",new Dict{{"build",build},{"version",request["version"]},{"launcher_pid",p.Id}});
            }
            return 0;
        }catch(Exception error){
            if(profile!=null)try{Status(profile,"failed",new Dict{{"error",error.Message}});}catch{}
            bool ru=request!=null&&Convert.ToString(request["language"])=="l_russian";
            string failure=(ru?"Не удалось автоматически обновить MyLitleOPT. Закройте лаунчер и запустите Install.cmd из папки обновлённого мода. Если Windows запрещает запись, используйте «Запуск от имени администратора».\n\n":"MyLitleOPT could not update automatically. Close the launcher and run Install.cmd from the updated mod folder. If Windows denies write access, use Run as administrator.\n\n");
            if(request!=null) switch(Convert.ToString(request["language"])) {
                case "l_simp_chinese":failure="自动更新失败。请等待Steam下载完成，再运行Install.cmd。若组件损坏，请使用Repair.cmd。\n\n";break;
                case "l_german":failure="Update fehlgeschlagen. Steam-Download abwarten, dann Install.cmd starten. Beschädigte Dateien mit Repair.cmd reparieren.\n\n";break;
                case "l_french":failure="Échec de la mise à jour. Attendez la fin du téléchargement Steam et lancez Install.cmd. Utilisez Repair.cmd si des fichiers sont endommagés.\n\n";break;
                case "l_spanish":failure="Error de actualización. Espera a que Steam termine y ejecuta Install.cmd. Usa Repair.cmd si hay archivos dañados.\n\n";break;
                case "l_braz_por":failure="Falha ao atualizar. Aguarde o download do Steam e execute Install.cmd. Use Repair.cmd se houver arquivos danificados.\n\n";break;
                case "l_japanese":failure="更新失敗。Steamのダウンロード後、Install.cmdを実行してください。破損時はRepair.cmdを使います。\n\n";break;
                case "l_korean":failure="업데이트 실패. Steam 다운로드를 마친 뒤 Install.cmd를 실행하세요. 손상된 파일은 Repair.cmd로 복구하세요.\n\n";break;
                case "l_polish":failure="Błąd aktualizacji. Poczekaj na pobranie ze Steam i uruchom Install.cmd. W razie uszkodzenia plików użyj Repair.cmd.\n\n";break;
            }
            if(!quiet)MessageBox.Show(failure+error.Message,"MyLitleOPT",MessageBoxButtons.OK,MessageBoxIcon.Error);
            Console.Error.WriteLine(error.Message);return 1;
        }finally{if(locked)mutex.ReleaseMutex();}
    }
}
