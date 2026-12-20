// Build with the .NET Framework C# compiler supplied with 64-bit Windows.
using System;
using System.IO;
using System.Text;
using System.Linq;
using System.Collections;
using System.Collections.Generic;
using System.Diagnostics;
using System.Security.Cryptography;
using System.Security.Principal;
using System.ComponentModel;
using System.Threading;
using System.Windows.Forms;
using System.Web.Script.Serialization;
using Microsoft.Win32;
using Dict = System.Collections.Generic.Dictionary<string, object>;

class Maintenance {
    const string Id = "MyLitleOPT.Stellaris.Windows";
    const string Folder = "MyLitleOPT", Settings = "launcher-settings.json";
    const string Receipt = "MyLitleOPT/install-state.json", Tx = ".mylitleopt-setup-journal";
    const string Entry = "./MyLitleOPT/MyLitleOPT.exe";
    const string PriorityKey = @"SOFTWARE\Microsoft\Windows NT\CurrentVersion\Image File Execution Options\stellaris.exe";
    const string PriorityValue = "CpuPriorityClass";
    const string PersonalBridgeHash = "a08e676bd64bac83d65fe83f233ea4e61112606ce77c8d55ac81e6bbac36d566";
    static readonly JavaScriptSerializer Json = new JavaScriptSerializer { MaxJsonLength = 16777216 };
    static readonly UTF8Encoding Utf8 = new UTF8Encoding(false);
    static readonly bool Ru = System.Globalization.CultureInfo.CurrentUICulture.TwoLetterISOLanguageName == "ru";
    static string T(string ru, string en) { return Ru ? ru : en; }
    static byte[] Encode(object value) { return Utf8.GetBytes(Json.Serialize(value)); }
    static Dict Read(string file) { return Json.Deserialize<Dict>(File.ReadAllText(file)); }
    static Dict Obj(Dict parent, string key) { return (Dict)parent[key]; }
    static string Hash(string path) {
        using (var f = File.OpenRead(path)) using(var h = SHA256.Create())
            return BitConverter.ToString(h.ComputeHash(f)).Replace("-", "").ToLowerInvariant();
    }
    static string PackageBuild(string source, Dict manifest, Dict files) {
        const string rel="runtime/edition.json";
        Require(files.ContainsKey(rel),"Missing runtime edition in release manifest");
        string path=Under(source,"payload/"+rel);
        Require(Hash(path)==(string)files[rel],"Damaged package: "+rel);
        var edition=Read(path);
        string build=(string)edition["build"];
        Require(build.Length==64 && build.All(c=>(c>='0' && c<='9') || (c>='a' && c<='f')),"Invalid build ID");
        Require((string)edition["version"]==(string)manifest["version"] &&
            (string)edition["game_sha256"]==(string)manifest["game_sha256"],"Release metadata differs from runtime edition");
        Require(!manifest.ContainsKey("build") || (string)manifest["build"]==build,"Release build differs from runtime edition");
        var marker=Read(Under(source,"mylitleopt.package.json"));
        Require((string)marker["id"]==Id && (string)marker["build"]==build &&
            (string)marker["version"]==(string)manifest["version"],"Workshop marker differs from runtime edition");
        Require(!marker.ContainsKey("game_sha256") || (string)marker["game_sha256"]==(string)manifest["game_sha256"],
            "Workshop target game differs from release");
        bool selective=edition.ContainsKey("compatibility_schema");
        Require(selective==manifest.ContainsKey("compatibility_schema") &&
            selective==marker.ContainsKey("compatibility_schema"),"Mixed compatibility metadata");
        if(selective) {
            Require(Convert.ToInt32(edition["compatibility_schema"])==1 &&
                Convert.ToInt32(manifest["compatibility_schema"])==1 &&
                Convert.ToInt32(marker["compatibility_schema"])==1,"Unknown compatibility schema");
            string catalog="runtime/compatibility.json",hash=(string)edition["compatibility_sha256"];
            Require(files.ContainsKey(catalog) && (string)files[catalog]==hash &&
                (string)manifest["compatibility_sha256"]==hash && (string)marker["compatibility_sha256"]==hash &&
                Hash(Under(source,"payload/"+catalog))==hash,"Damaged compatibility catalog");
            var policy=Read(Under(source,"payload/"+catalog));
            Require(Convert.ToInt32(policy["schema"])==1 &&
                (string)policy["baseline"]==(string)manifest["game_sha256"],"Compatibility baseline differs");
        }
        return build;
    }
    static void Require(bool ok, string why) { if (!ok) throw new InvalidDataException(why); }
    static Dict PrioritySnapshot() {
        using(var machine=RegistryKey.OpenBaseKey(RegistryHive.LocalMachine,RegistryView.Registry64))
        using(var image=machine.OpenSubKey(PriorityKey))
        using(var perf=image==null?null:image.OpenSubKey("PerfOptions")) {
            var value=new Dict{{"image",image!=null},{"key",perf!=null},{"exists",false}};
            if(perf!=null && perf.GetValueNames().Contains(PriorityValue,StringComparer.OrdinalIgnoreCase)) {
                var kind=perf.GetValueKind(PriorityValue);
                object data=perf.GetValue(PriorityValue,null,RegistryValueOptions.DoNotExpandEnvironmentNames);
                if(kind==RegistryValueKind.Binary || kind==RegistryValueKind.None) data=Convert.ToBase64String((byte[])data);
                value["exists"]=true;value["kind"]=(int)kind;value["data"]=data;
            }
            return value;
        }
    }
    static Dict HighPriority() { return new Dict{{"image",true},{"key",true},{"exists",true},{"kind",4},{"data",3}}; }
    static bool SamePriority(Dict a,Dict b) {
        return (bool)a["exists"]==(bool)b["exists"] && (!(bool)a["exists"] ||
            Convert.ToInt32(a["kind"])==Convert.ToInt32(b["kind"]) && Json.Serialize(a["data"])==Json.Serialize(b["data"]));
    }
    static void CheckPriority(Dict value) {
        Require(value["image"] is bool && value["key"] is bool && value["exists"] is bool,"Invalid priority backup");
        if(!(bool)value["exists"]) return;
        int kind=Convert.ToInt32(value["kind"]);
        Require((bool)value["image"] && (bool)value["key"] && new[]{-1,1,2,3,4,7,11}.Contains(kind),"Invalid priority value type");
        PriorityData(value);
    }
    static object PriorityData(Dict value) {
        var kind=(RegistryValueKind)Convert.ToInt32(value["kind"]);object data=value["data"];
        switch(kind) {
            case RegistryValueKind.DWord:return Convert.ToInt32(data);
            case RegistryValueKind.QWord:return Convert.ToInt64(data);
            case RegistryValueKind.Binary:case RegistryValueKind.None:return Convert.FromBase64String((string)data);
            case RegistryValueKind.MultiString:return ((IEnumerable)data).Cast<string>().ToArray();
            case RegistryValueKind.String:case RegistryValueKind.ExpandString:return (string)data;
            default:throw new InvalidDataException("Invalid priority value type");
        }
    }
    static void SetPriority(Dict value) {
        CheckPriority(value);
        using(var machine=RegistryKey.OpenBaseKey(RegistryHive.LocalMachine,RegistryView.Registry64)) {
            if((bool)value["exists"]) {
                using(var perf=machine.CreateSubKey(PriorityKey+@"\PerfOptions")) {
                    perf.SetValue(PriorityValue,PriorityData(value),(RegistryValueKind)Convert.ToInt32(value["kind"]));perf.Flush();
                }
            } else {
                using(var perf=machine.OpenSubKey(PriorityKey+@"\PerfOptions",true))
                    if(perf!=null) {perf.DeleteValue(PriorityValue,false);perf.Flush();}
                // Remove only empty keys created by us; never another setting or subkey.
                foreach(string path in new[]{PriorityKey+@"\PerfOptions",PriorityKey}) {
                    if((bool)value[path==PriorityKey?"image":"key"]) continue;
                    bool empty;
                    using(var key=machine.OpenSubKey(path)) empty=key!=null && key.ValueCount==0 && key.SubKeyCount==0;
                    if(empty) machine.DeleteSubKey(path,false);
                }
            }
        }
        Require(SamePriority(PrioritySnapshot(),value),"Registry priority verification failed");
    }
    static bool Administrator() {
        using(var identity=WindowsIdentity.GetCurrent()) return new WindowsPrincipal(identity).IsInRole(WindowsBuiltInRole.Administrator);
    }
    static void ApplyPriority(string journal,bool restore) {
        journal=Path.GetFullPath(journal);Regular(journal);
        Require(Path.GetFileName(journal)==Tx && File.ReadAllText(Under(journal,"owner"))==Id &&
            File.Exists(Under(journal,"plan.json")) && !File.Exists(Under(journal,"done")),"Invalid priority journal");
        var change=Read(Under(journal,"priority.json"));var before=Obj(change,"before");var after=Obj(change,"after");
        CheckPriority(before);CheckPriority(after);
        Require(SamePriority(before,HighPriority()) || SamePriority(after,HighPriority()),"Priority transaction must set or restore High");
        var current=PrioritySnapshot();var target=restore?before:after;
        if(SamePriority(current,target) && (bool)current["key"]==(bool)target["key"] && (bool)current["image"]==(bool)target["image"]) return;
        if(!SamePriority(current,before) && !SamePriority(current,after)) {
            Require(restore,"Priority changed during setup; retry");return;
        }
        try {SetPriority(target);}
        catch(Exception accessFailure) {
            if(!(accessFailure is UnauthorizedAccessException || accessFailure is System.Security.SecurityException) || Administrator()) throw;
            // Elevate only this fixed registry operation; file ownership stays with the caller.
            try {
                using(var child=Process.Start(new ProcessStartInfo {
                    FileName=Application.ExecutablePath,Arguments="priority-registry "+Quote(journal)+(restore?" restore":" apply"),
                    UseShellExecute=true,Verb="runas",WorkingDirectory=Path.GetDirectoryName(Application.ExecutablePath),WindowStyle=ProcessWindowStyle.Hidden
                })) {
                    child.WaitForExit();Require(child.ExitCode==0,"Windows priority setup failed: "+child.ExitCode);
                }
            } catch(Win32Exception error) {if(error.NativeErrorCode==1223)throw new OperationCanceledException();throw;}
            Require(SamePriority(PrioritySnapshot(),target),"Elevated registry verification failed");
        }
    }
    static Dict PreparePriority(Dict state,bool uninstall,out Dict receipt) {
        var current=PrioritySnapshot();receipt=null;
        Dict previous=state!=null && state.ContainsKey("priority_registry")?Obj(state,"priority_registry"):null;
        if(previous!=null) {
            Require(Convert.ToInt32(previous["schema"])==1,"Unknown priority receipt schema");
            CheckPriority(Obj(previous,"original"));
        }
        if(uninstall) {
            if(previous==null || !SamePriority(current,HighPriority())) return null;
            return new Dict{{"before",current},{"after",Obj(previous,"original")}};
        }
        using(var machine=RegistryKey.OpenBaseKey(RegistryHive.LocalMachine,RegistryView.Registry64))
        using(var image=machine.OpenSubKey(PriorityKey))
            Require(image==null || Convert.ToInt32(image.GetValue("UseFilter",0))==0,
                T("Для stellaris.exe уже настроен фильтр IFEO. Его настройки не изменены.","stellaris.exe already has an IFEO filter. Its settings were not changed."));
        // Keep the first backup across updates. A later manual change becomes the new baseline.
        var original=previous!=null && SamePriority(current,HighPriority())?Obj(previous,"original"):current;
        receipt=new Dict{{"schema",1},{"original",original}};
        return new Dict{{"before",current},{"after",HighPriority()}};
    }
    static Dict PriorityPreference(Dict state,bool manualInstall) {
        Dict previous=state!=null && state.ContainsKey("priority_preference")?Obj(state,"priority_preference"):null;
        Guid parsed;
        if(previous!=null && !manualInstall) {
            Require(Convert.ToInt32(previous["schema"])==1 && previous["enabled"] is bool &&
                Guid.TryParseExact((string)previous["generation"],"N",out parsed),"Invalid priority preference; run Install.cmd");
        }
        if(!manualInstall && previous!=null) return new Dict(previous);
        bool enabled=!manualInstall || MessageBox.Show(
            T("Включить высокий приоритет Stellaris?\n\nЭто необязательно. Windows может запросить права администратора. Если выбрать «Нет» или отклонить запрос Windows, мод установится и остальные оптимизации будут работать. Повторный Install снова предложит включить приоритет.",
              "Enable High priority for Stellaris?\n\nThis is optional. Windows may request administrator permission. Choose No or decline the Windows request to install the mod with all other optimizations. Running Install again offers this choice again."),
            "MyLitleOPT",MessageBoxButtons.YesNo,MessageBoxIcon.Question)==DialogResult.Yes;
        // A new manual decision invalidates a decline saved by an earlier game launch.
        return new Dict{{"schema",1},{"enabled",enabled},{"generation",Guid.NewGuid().ToString("N")}};
    }
    static void Regular(string path) {
        for (var p = new DirectoryInfo(Path.GetFullPath(path)); p != null; p = p.Parent) {
            FileAttributes a;
            try { a = File.GetAttributes(p.FullName); }
            catch (FileNotFoundException) { continue; } catch (DirectoryNotFoundException) { continue; }
            Require((a & FileAttributes.ReparsePoint) == 0, "Linked path: " + p.FullName);
        }
    }
    static string Under(string root, string rel) {
        Require(!String.IsNullOrWhiteSpace(rel) && !Path.IsPathRooted(rel) &&
            rel.Split('/').All(s => s.Length > 0 && s != "." && s != ".." &&
            s.IndexOfAny(Path.GetInvalidFileNameChars()) < 0 && s.TrimEnd(' ', '.') == s), "Invalid package path: " + rel);
        string p = Path.GetFullPath(Path.Combine(root, rel.Replace('/', Path.DirectorySeparatorChar)));
        Regular(p); return p;
    }
    static string Managed(string root, string rel) {
        Require(rel == Settings || rel.StartsWith(Folder + "/", StringComparison.Ordinal), "Unknown destination: " + rel);
        return Under(root, rel);
    }
    static bool Stock(object entry) {
        string p = Convert.ToString(entry).Replace('\\', '/');
        return String.Equals(p, "./stellaris.exe", StringComparison.OrdinalIgnoreCase) ||
               String.Equals(p, "stellaris.exe", StringComparison.OrdinalIgnoreCase);
    }
    static bool Personal(object entry) {
        string path=Convert.ToString(entry);
        return Path.IsPathRooted(path) &&
            String.Equals(Path.GetFileName(path),"MyLitleOPTLauncher.exe",StringComparison.OrdinalIgnoreCase) &&
            File.Exists(path) && Hash(path)==PersonalBridgeHash;
    }
    static void Atomic(string path, Action<string> writer) {
        Directory.CreateDirectory(Path.GetDirectoryName(path));
        string tmp = Path.Combine(Path.GetDirectoryName(path), ".mlo-" + Guid.NewGuid().ToString("N") + ".tmp");
        try {
            writer(tmp);
            if (File.Exists(path)) File.Replace(tmp, path, null); else File.Move(tmp, path);
        } finally { if (File.Exists(tmp)) File.Delete(tmp); }
    }
    static void DeleteEmpty(string root, IEnumerable<string> files) {
        var dirs = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        string stop = Path.GetFullPath(root);
        foreach (string file in files) {
            for (string p = Path.GetDirectoryName(file); p != null && !p.Equals(stop,StringComparison.OrdinalIgnoreCase); p=Path.GetDirectoryName(p))
                dirs.Add(p);
        }
        foreach (string p in dirs.OrderByDescending(v=>v.Length)) {
            Regular(p);
            if (Directory.Exists(p) && !Directory.EnumerateFileSystemEntries(p).Any()) Directory.Delete(p);
        }
    }
    // A journal is durable before any destination is modified. The settings file is written last.
    static void Recover(string root) {
        string j = Under(root, Tx);
        if (!Directory.Exists(j)) return;
        string marker=Under(j,"owner");
        Require(File.Exists(marker) && File.ReadAllText(marker)==Id, "Unrecognized setup journal: "+j);
        string plan=Under(j,"plan.json");
        var touched=new List<string>();
        if (File.Exists(plan) && !File.Exists(Under(j,"done"))) {
            string priority=Under(j,"priority.json");
            if(File.Exists(priority)) {
                var change=Read(priority);var before=Obj(change,"before");var after=Obj(change,"after");
                CheckPriority(before);CheckPriority(after);
                ApplyPriority(j,true);
            }
            foreach(var pair in Read(plan).Reverse()) {
                string dest=Managed(root,pair.Key); touched.Add(dest);
                if(pair.Value==null) { if(File.Exists(dest)) File.Delete(dest); }
                else {
                    string key=(string)pair.Value;
                    Require(key.Length==8 && key.All(Char.IsDigit),"Invalid journal");
                    string bak=Under(j,key); Atomic(dest,t=>File.Copy(bak,t));
                }
            }
            DeleteEmpty(root,touched);
            Atomic(Under(j,"done"),p=>File.WriteAllText(p,Id,Utf8));
        }
        // Only the flat files written by this transaction are admissible here.
        foreach (var f in Directory.GetFileSystemEntries(j)) {
            Regular(f); string n=Path.GetFileName(f);
            Require(File.Exists(f) && (n=="owner" || n=="plan.json" || n=="priority.json" || n=="done" ||
                (n.Length==8 && n.All(Char.IsDigit)) || (n.StartsWith(".mlo-") && n.EndsWith(".tmp"))),"Unexpected journal entry: "+n);
        }
        if(File.Exists(plan)) File.Delete(plan);
        foreach (var f in Directory.GetFiles(j).Where(f=>Path.GetFileName(f)!="owner")) File.Delete(f);
        File.Delete(marker); Directory.Delete(j);
    }
    class Change { public string Rel, Source, Expected; public byte[] Bytes; }
    static void Commit(string root, List<Change> changes,Dict priority,Action priorityDeclined=null) {
        var names=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach(var ch in changes) Require(names.Add(ch.Rel),"Duplicate target: "+ch.Rel);
        string j=Under(root,Tx); Directory.CreateDirectory(j); File.WriteAllText(Under(j,"owner"),Id,Utf8);
        try {
            var plan=new Dict();
            foreach(var ch in changes) {
                string dest=Managed(root,ch.Rel), key=plan.Count.ToString("D8");
                if(File.Exists(dest)) { File.Copy(dest,Under(j,key)); plan[ch.Rel]=key; } else plan[ch.Rel]=null;
            }
            Atomic(Under(j,"plan.json"),p=>File.WriteAllBytes(p,Encode(plan)));
            if(priority!=null) {
                CheckPriority(Obj(priority,"before"));CheckPriority(Obj(priority,"after"));
                Atomic(Under(j,"priority.json"),p=>File.WriteAllBytes(p,Encode(priority)));
                Require(SamePriority(PrioritySnapshot(),Obj(priority,"before")),"Priority changed during setup; retry");
                try {ApplyPriority(j,false);}
                catch(OperationCanceledException) {
                    if(priorityDeclined==null) throw;
                    var now=PrioritySnapshot();var before=Obj(priority,"before");
                    Require(SamePriority(now,before) && (bool)now["key"]==(bool)before["key"] &&
                        (bool)now["image"]==(bool)before["image"],"Registry changed during declined setup; recovery required");
                    File.Delete(Under(j,"priority.json"));
                    priorityDeclined();
                    Console.WriteLine(T("Права администратора не предоставлены. Устанавливаем мод без изменения приоритета.",
                        "Administrator permission declined. Installing the mod without changing priority."));
                }
            }
            foreach(var ch in changes) {
                string dest=Managed(root,ch.Rel);
                if(ch.Source!=null) Atomic(dest,t=>{
                    File.Copy(ch.Source,t);
                    Require(Hash(t)==ch.Expected,"Workshop file changed during setup: "+ch.Rel);
                });
                else if(ch.Bytes!=null) Atomic(dest,t=>File.WriteAllBytes(t,ch.Bytes));
                else if(File.Exists(dest)) File.Delete(dest);
            }
            Atomic(Under(j,"done"),p=>File.WriteAllText(p,Id,Utf8));
        } finally { Recover(root); }
        DeleteEmpty(root,changes.Select(ch=>Managed(root,ch.Rel)));
    }
    static string SelectDir(string label) {
        using(var dialog = new FolderBrowserDialog { Description = label, ShowNewFolderButton=false }) {
            if(dialog.ShowDialog()!=DialogResult.OK) throw new OperationCanceledException();
            return Path.GetFullPath(dialog.SelectedPath);
        }
    }
    static string FindGame(string source) {
        var candidates=new List<string>();
        for(var dir=new DirectoryInfo(source);dir!=null;dir=dir.Parent) {
            if(dir.Name.Equals("steamapps",StringComparison.OrdinalIgnoreCase)) candidates.Add(Path.Combine(dir.FullName,"common","Stellaris"));
            if(File.Exists(Path.Combine(dir.FullName,Settings))) candidates.Add(dir.FullName);
        }
        string steam=Convert.ToString(Registry.GetValue(@"HKEY_CURRENT_USER\Software\Valve\Steam","SteamPath",""));
        if(steam.Length>0) {
            candidates.Add(Path.Combine(steam,"steamapps","common","Stellaris"));
            string vdf=Path.Combine(steam,"steamapps","libraryfolders.vdf");
            if(File.Exists(vdf)) foreach(string line in File.ReadLines(vdf)) {
                string[] p=line.Split('"');
                if(p.Length>=4 && p[1]=="path") candidates.Add(Path.Combine(p[3].Replace(@"\\",@"\"),"steamapps","common","Stellaris"));
            }
        }
        return candidates.FirstOrDefault(p=>File.Exists(Path.Combine(p,Settings)) && File.Exists(Path.Combine(p,"stellaris.exe")))
            ?? SelectDir(T("Выберите папку Stellaris со stellaris.exe","Select the Stellaris folder containing stellaris.exe"));
    }
    static void RestoreDefaultDescriptor(string game) {
        string profile=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments),"Paradox Interactive","Stellaris");
        string journal=Path.Combine(profile,".mylitleopt-descriptor-v1.json");
        if(!File.Exists(journal)) return;
        Regular(journal);
        var row=Read(journal);
        Require((string)row["id"]==Id,"Unknown profile journal");
        if(!row.ContainsKey("game") || !String.Equals((string)row["game"],game,StringComparison.OrdinalIgnoreCase)) return;
        string relative=(string)row["descriptor"];
        Require(relative.StartsWith("mod/",StringComparison.OrdinalIgnoreCase) && relative.Split('/').Length==2 &&
            relative.EndsWith(".mod",StringComparison.OrdinalIgnoreCase),"Invalid descriptor journal");
        string path=Under(profile,relative);
        if(File.Exists(path) && Hash(path)==(string)row["temporary"])
            Atomic(path,t=>File.WriteAllBytes(t,Convert.FromBase64String((string)row["original"])));
        string run=(string)row["projection"];
        Require(run.StartsWith("run-") && run.IndexOfAny(Path.GetInvalidFileNameChars())<0,"Invalid projection");
        string folder=Under(profile,".mylitleopt-portable/"+run);
        string owner=Under(folder,".mlopt-owned");
        if(row.ContainsKey("files") && File.Exists(owner) && File.ReadAllText(owner)==Id) {
            var files=((IEnumerable)row["files"]).Cast<string>().Select(r=>Under(folder,r)).ToArray();
            foreach(string f in files) if(File.Exists(f)) File.Delete(f);
            DeleteEmpty(Under(profile,".mylitleopt-portable"),files);
            string parent=Path.GetDirectoryName(folder);
            if(!Directory.EnumerateFileSystemEntries(parent).Any()) Directory.Delete(parent);
        }
        if(!Directory.Exists(folder)) File.Delete(journal);
    }
    static void Execute(string action,string source,string root,bool yes) {
        root=Path.GetFullPath(root); source=Path.GetFullPath(source);
        Require(File.Exists(Path.Combine(root,"stellaris.exe")) && File.Exists(Path.Combine(root,Settings)),"Stellaris game folder: "+root);
        string receipt=Managed(root,Receipt), journal=Under(root,Tx);
        string title=action=="uninstall"?T("Удаление","Uninstall"):action=="repair"?T("Полная переустановка","Force reinstall"):T("Установка","Install");
        string populationWarning=action=="uninstall" && File.Exists(Under(root,Folder+"/runtime/ai_population_notice.py")) ?
            T("Перед удалением восстановите население в каждой нужной партии: с включённым модом выполните event mlopt122_recovery.1, дождитесь успеха и сохраните в НОВЫЙ файл. Старые сохранения всё ещё требуют мод. Uninstall и Repair не восстанавливают население. Если не сделали это — нажмите Отмена.\n\n",
              "Before uninstalling, recover each campaign: with the mod enabled, run event mlopt122_recovery.1, wait for success, and save to a NEW file. Older saves still require the mod. Uninstall and Repair do not restore population. Cancel if you have not done this.\n\n") : "";
        if(!yes && MessageBox.Show(title+" MyLitleOPT\n\n"+root+"\n\n"+populationWarning+
            T("Компоненты и частный Python находятся в папке MyLitleOPT. Изменяется основной путь запуска в launcher-settings.json. Высокий приоритет необязателен: отказ в правах администратора при его включении не отменяет установку. При удалении восстанавливается прежнее значение реестра, если его не меняли вручную. Закройте игру и лаунчер. Продолжить?",
              "The components and private Python live inside MyLitleOPT. Setup updates launcher-settings.json. High priority is optional: declining administrator permission to enable it does not cancel installation. Uninstall restores the previous registry value unless changed manually. Close the game and launcher. Continue?"),
            "MyLitleOPT",MessageBoxButtons.OKCancel,MessageBoxIcon.Information)!=DialogResult.OK) throw new OperationCanceledException();
        bool locked=false;
        using(var mutex=new Mutex(false,@"Local\MyLitleOPT_Stellaris_Launch")) {
            try {
                try {locked=mutex.WaitOne(0);} catch(AbandonedMutexException){locked=true;}
                Require(locked && Process.GetProcessesByName("stellaris").Length==0,T("Сначала закройте Stellaris.","Please close Stellaris first."));
                if(Directory.Exists(journal)) Recover(root);
                var state=File.Exists(receipt)?Read(receipt):null;
                Require(state==null || (string)state["id"]==Id,"Unrecognized installation receipt");
                Require(state==null || !state.ContainsKey("schema") || Convert.ToInt32(state["schema"])==1,
                    T("Неизвестный формат журнала установки. Запустите Install.cmd из актуального пакета мода.",
                      "Unknown installation receipt format. Run Install.cmd from the current mod package."));
                if (state!=null) RestoreDefaultDescriptor(root);
                string cfg=Managed(root,Settings); var current=Read(cfg);
                Require((string)current["gameId"]=="stellaris","Not the Stellaris launcher");
                var changes=new List<Change>();
                Dict priority=null,priorityReceipt;Action priorityDeclined=null;
                Dict before=state==null?new Dict():Obj(state,"files");
                if(action=="uninstall") {
                    if(state==null) return;
                    priority=PreparePriority(state,true,out priorityReceipt);
                    foreach(string rel in before.Keys) changes.Add(new Change{Rel=Folder+"/"+rel});
                    changes.Add(new Change{Rel=Receipt});
                    if(Entry==(string)current["exePath"]) {
                        byte[] original=Convert.FromBase64String((string)state["original"]);
                        if((string)state["configuredHash"]==Hash(cfg)) changes.Add(new Change{Rel=Settings,Bytes=original});
                        else {current["exePath"]=Json.Deserialize<Dict>(Utf8.GetString(original).TrimStart('\uFEFF'))["exePath"];
                            changes.Add(new Change{Rel=Settings,Bytes=Encode(current)});}
                    }
                } else {
                    Require(state!=null || !Directory.Exists(Under(root,Folder)), "MyLitleOPT folder already exists without a receipt");
                    bool previousEntry=Stock(current["exePath"]) || Personal(current["exePath"]);
                    Require(previousEntry || (state!=null && (string)current["exePath"]==Entry),
                        T("В лаунчере настроена другая программа. Сначала восстановите обычный запуск Stellaris.","Another main launcher is configured. Restore the stock Stellaris entry first."));
                    if(!File.Exists(Path.Combine(source,"release.json")) && state!=null) source=(string)state["package"];
                    if(!File.Exists(Path.Combine(source,"release.json")) && !yes) source=SelectDir(T("Выберите папку Workshop с release.json","Select the Workshop package containing release.json"));
                    var manifest=Read(Under(source,"release.json"));
                    Require((string)manifest["id"]==Id && Convert.ToInt32(manifest["schema"])==1,"Unknown release format");
                    var files=Obj(manifest,"files"); var allowed=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
                    string build=PackageBuild(source,manifest,files);
                    // Installation copies our files only. Native admission for a
                    // future executable is separately enforced on EVERY launch.
                    Require(Hash(Path.Combine(root,"stellaris.exe"))==(string)manifest["game_sha256"] ||
                        (manifest.ContainsKey("compatibility_schema") && Convert.ToInt32(manifest["compatibility_schema"])==1),
                        T("Версия stellaris.exe отличается от версии пакета. Проверьте обновление мода.","Unsupported stellaris.exe. Check for a matching mod update."));
                    bool replaceAll=action=="repair" || state==null || !state.ContainsKey("build") || (string)state["build"]!=build;
                    foreach(var row in files) {
                        string rel=row.Key, dst=Managed(root,Folder+"/"+rel);
                        Require(rel!="install-state.json" && allowed.Add(rel),"Reserved or duplicate file "+rel);
                        string src=Under(source,"payload/"+rel);
                        Require(Hash(src)==(string)row.Value,"Damaged package: "+rel);
                        Require(!File.Exists(dst) || before.ContainsKey(rel),"Destination belongs to another program: "+rel);
                        if(replaceAll || !File.Exists(dst) || Hash(dst)!=(string)row.Value)
                            changes.Add(new Change{Rel=Folder+"/"+rel,Source=src,Expected=(string)row.Value});
                    }
                    foreach(string rel in before.Keys.Where(k=>!allowed.Contains(k))) changes.Add(new Change{Rel=Folder+"/"+rel});
                    string saved=previousEntry?Convert.ToBase64String(File.ReadAllBytes(cfg)):(string)state["original"];
                    current["exePath"]=Entry;
                    byte[] next=previousEntry?Encode(current):File.ReadAllBytes(cfg);
                    string configuredHash=previousEntry?Digest(next):(string)state["configuredHash"];
                    var fresh=new Dict{{"schema",1},{"id",Id},{"package",source},{"version",manifest["version"]},
                        {"build",build},{"game_sha256",manifest["game_sha256"]},{"files",files},
                        {"original",saved},{"configuredHash",configuredHash}};
                    var preference=PriorityPreference(state,action=="install" && !yes);
                    priorityReceipt=state!=null && state.ContainsKey("priority_registry")?Obj(state,"priority_registry"):null;
                    if((bool)preference["enabled"]) priority=PreparePriority(state,false,out priorityReceipt);
                    fresh["priority_registry"]=priorityReceipt;
                    fresh["priority_preference"]=preference;
                    var receiptChange=new Change{Rel=Receipt,Bytes=Encode(fresh)};
                    priorityDeclined=()=>{
                        preference["enabled"]=false;
                        fresh["priority_registry"]=state!=null && state.ContainsKey("priority_registry")?Obj(state,"priority_registry"):null;
                        receiptChange.Bytes=Encode(fresh);
                    };
                    changes.Add(receiptChange);
                    if(previousEntry) changes.Add(new Change{Rel=Settings,Bytes=next});
                }
                Commit(root,changes,priority,priorityDeclined);
            } finally {if(locked) mutex.ReleaseMutex();}
        }
    }
    static string Digest(byte[] data) {using(var h=SHA256.Create())return BitConverter.ToString(h.ComputeHash(data)).Replace("-","").ToLowerInvariant();}
    static string Quote(string value) {
        var b=new StringBuilder("\"");int slashes=0;
        foreach(char ch in value) {
            if(ch=='\\') {slashes++;continue;}
            b.Append('\\',slashes*(ch=='"'?2:1)+(ch=='"'?1:0));slashes=0;b.Append(ch);
        }
        return b.Append('\\',slashes*2).Append('"').ToString();
    }
    [STAThread] public static int Main(string[] args) {
        bool yes=args.Contains("--yes");
        try {
            if(args.Length>0 && args[0]=="priority-registry") {
                Require(args.Length==3 && (args[2]=="apply" || args[2]=="restore") && Administrator(),"Invalid elevated registry command");
                ApplyPriority(args[1],args[2]=="restore");return 0;
            }
            Require(args.Length>=2 && new[]{"install","repair","uninstall"}.Contains(args[0]),"Usage: setup install|repair|uninstall package [game] [--yes]");
            string root=args.Length>=3 && args[2]!="--yes"?args[2]:FindGame(args[1]);
            Execute(args[0],args[1],root,yes);
            string done=args[0]=="uninstall"?T("MyLitleOPT удалён. Можно запускать Stellaris.","MyLitleOPT removed. You can launch Stellaris."):
                T("Готово. Включите MyLitleOPT в наборе модов и запускайте Stellaris через Steam.","Ready. Enable MyLitleOPT in your playset and start Stellaris through Steam.");
            if(!yes) MessageBox.Show(done,"MyLitleOPT",MessageBoxButtons.OK,MessageBoxIcon.Information);
            Console.WriteLine(done); return 0;
        } catch(OperationCanceledException){return 2;}
        catch(Exception e){
            var canceled=e as Win32Exception;
            if(canceled!=null && canceled.NativeErrorCode==1223) {
                Console.Error.WriteLine(T("Установка отменена в UAC. Игра и реестр не изменены.","Setup elevation was declined. The game and registry were not changed."));return 2;
            }
            string message=e.Message;
            if(e is UnauthorizedAccessException) message+="\n"+T("Windows запретила запись. Закройте лаунчер. Для защищённой библиотеки запустите эту команду через «Запуск от имени администратора».",
                "Windows denied write access. Close the launcher. For a protected library, right-click the same command and choose Run as administrator.");
            if(!yes && !(args.Length>0 && args[0]=="priority-registry")) MessageBox.Show(message,"MyLitleOPT",MessageBoxButtons.OK,MessageBoxIcon.Error);
            Console.Error.WriteLine(message); return 1;
        }
    }
}
