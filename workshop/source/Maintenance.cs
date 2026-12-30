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
static string ReadLanguage175() {
        try {
            string dir=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments),"Paradox Interactive","Stellaris");
            foreach(string name in new string[]{"pdx_settings.txt","settings.txt"}) {
                try {
                    var f=new FileInfo(Path.Combine(dir,name));
                    if(!f.Exists||f.Length>1048576||(f.Attributes&FileAttributes.ReparsePoint)!=0)continue;
                    string regex=name=="pdx_settings.txt"?@"(?m)(?:^|[{])[ \t]*""?language""?\s*=\s*\{[^{}#]{0,1024}?\bvalue""?\s*=\s*""(l_[a-z_]+)""":@"(?m)^[ \t]*""?language""?\s*=\s*""(l_[a-z_]+)""";
                    var m=System.Text.RegularExpressions.Regex.Match(File.ReadAllText(f.FullName),regex);
                    if(m.Success) {
                        string id=m.Groups[1].Value;
                        return Array.IndexOf(new string[]{"l_english","l_russian","l_french","l_german","l_spanish","l_braz_por","l_japanese","l_korean","l_polish","l_simp_chinese"},id)>=0?id:"l_english";
                    }
                } catch(IOException) {} catch(UnauthorizedAccessException) {} catch(System.Security.SecurityException) {}
            }
        } catch(IOException) {} catch(UnauthorizedAccessException) {} catch(System.Security.SecurityException) {}
        return System.Globalization.CultureInfo.CurrentUICulture.TwoLetterISOLanguageName=="ru"?"l_russian":"l_english";
    }
    static readonly string Language175=ReadLanguage175();
    static readonly int Locale175=Array.IndexOf(new string[]{"l_simp_chinese","l_german","l_french","l_spanish","l_braz_por","l_japanese","l_korean","l_polish"}, Language175);
    static readonly Dictionary<string,string[]> Text175=new Dictionary<string,string[]>{
        {"stellaris.exe already has an IFEO filter. Its settings were not changed.",new string[]{"stellaris.exe已有IFEO筛选器，设置未改动。","Für stellaris.exe gibt es einen IFEO-Filter. Keine Änderung.","Un filtre IFEO existe déjà pour stellaris.exe. Aucun changement.","stellaris.exe ya tiene un filtro IFEO. No se modificó.","stellaris.exe já tem um filtro IFEO. Nenhuma alteração.","stellaris.exeにはIFEOフィルターがあるため設定は変更しません。","stellaris.exe에 이미 IFEO 필터가 있어 변경하지 않았습니다.","Istnieje filtr IFEO dla stellaris.exe. Nie zmieniono ustawień."}},
        {"Enable High priority for Stellaris?\n\nThis is optional. Windows may request administrator permission. Choose No or decline the Windows request to install the mod with all other optimizations. Running Install again offers this choice again.",new string[]{"为Stellaris启用高优先级吗？此项可选，Windows可能请求管理员权限。选择否或拒绝授权仍可安装其他优化。重新运行安装程序可再次选择。","Hohe Priorität für Stellaris aktivieren? Windows fragt eventuell nach Administratorrechten. Bei Nein oder Ablehnung werden die übrigen Funktionen installiert. Erneutes Installieren bietet die Wahl wieder an.","Activer la priorité haute de Stellaris ? Windows peut demander des droits administrateur. Non ou un refus installe les autres fonctions. Relancer l’installation permet de changer ce choix.","¿Activar prioridad alta para Stellaris? Windows puede pedir permisos de administrador. Si eliges No o los deniegas, se instalan las demás funciones. Puedes volver a ejecutar la instalación para cambiarlo.","Ativar prioridade alta para Stellaris? O Windows pode pedir permissão de administrador. Se escolher Não ou recusar, os outros recursos serão instalados. Execute a instalação novamente para mudar de opção.","Stellarisの優先度を高くしますか？ Windowsが管理者権限を求めることがあります。「いいえ」または拒否でも他の機能は導入されます。再インストール時に選び直せます。","Stellaris 우선순위를 높일까요? Windows에서 관리자 권한을 요청할 수 있습니다. 아니요를 누르거나 거부해도 다른 기능은 설치됩니다. 다시 설치하면 선택할 수 있습니다.","Włączyć wysoki priorytet Stellaris? Windows może poprosić o prawa administratora. Odpowiedź Nie lub odmowa pozwala zainstalować pozostałe funkcje. Ponowna instalacja umożliwia zmianę."}},
        {"Administrator permission declined. Installing the mod without changing priority.",new string[]{"未授权。继续安装，优先级不变。","Keine Freigabe. Installation ohne Prioritätsänderung.","Autorisation refusée. Installation sans changer la priorité.","Permiso denegado. Se instala sin cambiar la prioridad.","Permissão recusada. Instalando sem alterar a prioridade.","許可されませんでした。優先度を変えずに続行します。","권한이 거부되었습니다. 우선순위 변경 없이 설치합니다.","Odmowa uprawnień. Instalacja bez zmiany priorytetu."}},
        {"Select the Stellaris folder containing stellaris.exe",new string[]{"选择包含stellaris.exe的文件夹","Ordner mit stellaris.exe wählen","Sélectionnez le dossier contenant stellaris.exe","Selecciona la carpeta con stellaris.exe","Selecione a pasta com stellaris.exe","stellaris.exeのあるフォルダーを選択","stellaris.exe가 있는 폴더 선택","Wybierz folder z plikiem stellaris.exe"}},
        {"Uninstall",new string[]{"卸载","Deinstallieren","Désinstaller","Desinstalar","Desinstalar","削除","제거","Odinstaluj"}},
        {"Force reinstall",new string[]{"强制重装","Neuinstallation","Forcer la réinstallation","Forzar reinstalación","Forçar reinstalação","強制再インストール","강제 재설치","Wymuś ponowną instalację"}},
        {"Install",new string[]{"安装","Installieren","Installer","Instalar","Instalar","インストール","설치","Zainstaluj"}},
        {"Before uninstalling, recover each campaign: with the mod enabled, run event mlopt122_recovery.1, wait for success, and save to a NEW file. Older saves still require the mod. Uninstall and Repair do not restore population. Cancel if you have not done this.\n\n",new string[]{"使用过122版人口合并系统的每个存档都需要恢复。启用模组，以普通帝国载入，然后在控制台运行\nevent mlopt122_recovery.1\n等待成功提示，另存为新文件后才能卸载。旧存档仍需要模组。Repair.cmd只修复文件。 若尚未恢复，请取消。\n\n","Bei jeder mit dem Bevölkerungssystem ab 122 umgewandelten Partie Mod aktivieren, als normales Reich laden und in der Konsole ausführen\nevent mlopt122_recovery.1\nErfolg abwarten und in einer NEUEN Datei speichern, erst dann deinstallieren. Alte Spielstände brauchen die Mod. Repair.cmd repariert nur Dateien. Ohne Wiederherstellung bitte abbrechen.\n\n","Pour chaque partie convertie avec le système de population depuis la version 122, activez le mod, jouez un empire ordinaire et tapez dans la console\nevent mlopt122_recovery.1\nAttendez le succès et enregistrez dans un NOUVEAU fichier avant de désinstaller. Les anciens fichiers exigent le mod. Repair.cmd ne répare que les fichiers. Annulez si la récupération reste à faire.\n\n","Para cada partida convertida con el sistema de población desde la versión 122, activa el mod, carga un imperio normal y ejecuta en la consola\nevent mlopt122_recovery.1\nEspera la confirmación y guarda en un archivo NUEVO antes de desinstalar. Los anteriores aún necesitan el mod. Repair.cmd solo repara archivos. Cancela si falta recuperar alguna partida.\n\n","Para cada partida convertida com o sistema de população desde a versão 122, ative o mod, jogue com um império comum e use o console\nevent mlopt122_recovery.1\nAguarde a confirmação e salve em um NOVO arquivo antes de desinstalar. Arquivos antigos ainda precisam do mod. Repair.cmd só repara arquivos. Cancele se ainda não recuperou as partidas.\n\n","バージョン122以降の人口集約で変換した各セーブは、MODを有効にして通常帝国で読み込み、コンソールで次を実行してください。\nevent mlopt122_recovery.1\n成功を確認して新しいファイルに保存した後で削除できます。古いセーブにはMODが必要です。Repair.cmdはファイルのみを修復します。 復元が済んでいない場合はキャンセルしてください。\n\n","122 버전부터 인구를 통합한 각 게임은 모드를 켜고 일반 제국으로 불러와 콘솔에서 실행하세요.\nevent mlopt122_recovery.1\n성공을 확인하고 새 파일에 저장한 뒤 제거하세요. 이전 저장에는 모드가 필요합니다. Repair.cmd는 파일만 복구합니다. 아직 복구하지 않았다면 취소하세요.\n\n","Dla każdej kampanii przekształconej systemem ludności od wersji 122 włącz mod, wczytaj grę jako zwykłe państwo i wpisz w konsoli\nevent mlopt122_recovery.1\nPoczekaj na sukces i zapisz w NOWYM pliku przed odinstalowaniem. Starsze zapisy wymagają moda. Repair.cmd naprawia tylko pliki. Anuluj, jeśli nie odzyskano jeszcze zapisów.\n\n"}},
        {"The components and private Python live inside MyLitleOPT. Setup updates launcher-settings.json. High priority is optional: declining administrator permission to enable it does not cancel installation. Uninstall restores the previous registry value unless changed manually. Close the game and launcher. Continue?",new string[]{"组件和独立Python存放在MyLitleOPT中。安装程序会更新launcher-settings.json。高优先级可选，拒绝授权不会取消安装。卸载将恢复未被手动修改的原注册表值。请关闭游戏和启动器。继续吗？","Komponenten und eigenes Python liegen in MyLitleOPT. Setup ändert launcher-settings.json. Hohe Priorität ist optional. Ablehnen verhindert die Installation nicht. Beim Entfernen wird der alte Registrierungswert wiederhergestellt, sofern nicht manuell geändert. Spiel und Launcher schließen. Fortfahren?","Les composants et Python privé résident dans MyLitleOPT. L’installation modifie launcher-settings.json. La priorité haute est facultative. Refuser les droits ne bloque pas l’installation. La désinstallation rétablit l’ancienne valeur du registre sauf modification manuelle. Fermez le jeu et le lanceur. Continuer ?","Los componentes y Python privado están en MyLitleOPT. Se actualiza launcher-settings.json. La prioridad alta es opcional. Denegar permisos no cancela la instalación. Al desinstalar se restaura el valor previo del registro salvo cambios manuales. Cierra juego y lanzador. ¿Continuar?","Os componentes e o Python privado ficam em MyLitleOPT. A instalação atualiza launcher-settings.json. A prioridade alta é opcional. Recusar permissão não cancela a instalação. A remoção restaura o valor anterior do registro, salvo mudança manual. Feche o jogo e o inicializador. Continuar?","本体と専用PythonをMyLitleOPTに置き、launcher-settings.jsonを更新します。優先度の変更は任意です。権限を拒否しても導入できます。手動で変更していないレジストリ値は削除時に元に戻ります。ゲームとランチャーを閉じてください。続行しますか？","구성 요소와 전용 Python은 MyLitleOPT에 두고 launcher-settings.json을 갱신합니다. 높은 우선순위는 선택 사항입니다. 거부해도 설치됩니다. 직접 바꾸지 않은 레지스트리 값은 제거 시 복원됩니다. 게임과 런처를 닫으세요. 계속할까요?","Składniki i prywatny Python są w MyLitleOPT. Instalator zmienia launcher-settings.json. Wysoki priorytet jest opcjonalny. Odmowa nie przerywa instalacji. Odinstalowanie przywraca poprzednią wartość rejestru, jeśli nie zmieniono jej ręcznie. Zamknij grę i program uruchamiający. Kontynuować?"}},
        {"Please close Stellaris first.",new string[]{"请先关闭Stellaris。","Stellaris zuerst schließen.","Fermez d’abord Stellaris.","Cierra Stellaris primero.","Feche Stellaris primeiro.","先にStellarisを終了してください。","먼저 Stellaris를 종료하세요.","Najpierw zamknij Stellaris."}},
        {"Unknown installation receipt format. Run Install.cmd from the current mod package.",new string[]{"无法识别安装记录。请运行最新版的Install.cmd。","Unbekanntes Installationsprotokoll. Aktuelle Install.cmd nutzen.","Reçu inconnu. Exécutez le dernier Install.cmd.","Registro de instalación desconocido. Usa el Install.cmd actual.","Registro de instalação desconhecido. Use o Install.cmd atual.","導入記録を確認できません。最新版のInstall.cmdを使ってください。","설치 기록을 읽을 수 없습니다. 최신 Install.cmd를 실행하세요.","Nieznany zapis instalacji. Użyj bieżącego Install.cmd."}},
        {"Another main launcher is configured. Restore the stock Stellaris entry first.",new string[]{"已设置其他启动器。请先恢复原有Stellaris启动项。","Anderer Launcher eingestellt. Erst den Stellaris-Standardeintrag wiederherstellen.","Autre lanceur configuré. Rétablissez d’abord le lancement normal.","Hay otro lanzador configurado. Restaura primero el inicio normal.","Outro inicializador configurado. Restaure a entrada padrão.","別のランチャーが設定されています。元の起動設定に戻してください。","다른 런처가 설정되었습니다. 기본 실행 항목을 복원하세요.","Skonfigurowano inny program uruchamiający. Przywróć domyślny wpis."}},
        {"Select the Workshop package containing release.json",new string[]{"选择包含release.json的创意工坊文件夹","Workshop-Ordner mit release.json wählen","Sélectionnez le dossier Workshop contenant release.json","Selecciona la carpeta de Workshop con release.json","Selecione a pasta da Oficina com release.json","release.jsonを含むワークショップのフォルダーを選択","release.json이 있는 창작마당 폴더 선택","Wybierz folder Warsztatu z release.json"}},
        {"Unsupported stellaris.exe. Check for a matching mod update.",new string[]{"不支持当前stellaris.exe。请检查模组更新。","Unbekannte stellaris.exe. Nach Mod-Update suchen.","stellaris.exe non pris en charge. Vérifiez les mises à jour du mod.","stellaris.exe incompatible. Busca una actualización del mod.","stellaris.exe incompatível. Verifique as atualizações do mod.","未対応のstellaris.exeです。MODの更新を確認してください。","호환되지 않는 stellaris.exe입니다. 모드 업데이트를 확인하세요.","Niezgodny stellaris.exe. Sprawdź aktualizacje moda."}},
        {"MyLitleOPT removed. You can launch Stellaris.",new string[]{"MyLitleOPT已卸载。可以启动游戏。","MyLitleOPT entfernt. Stellaris kann starten.","MyLitleOPT désinstallé. Vous pouvez lancer le jeu.","MyLitleOPT eliminado. Puedes iniciar Stellaris.","MyLitleOPT removido. Você pode iniciar Stellaris.","削除しました。Stellarisを起動できます。","제거했습니다. Stellaris를 실행할 수 있습니다.","Usunięto MyLitleOPT. Można uruchomić Stellaris."}},
        {"Ready. Enable MyLitleOPT in your playset and start Stellaris through Steam.",new string[]{"安装完成。请启用MyLitleOPT并通过Steam启动。","Fertig. MyLitleOPT aktivieren und Stellaris über Steam starten.","Prêt. Activez MyLitleOPT et lancez Stellaris via Steam.","Listo. Activa MyLitleOPT e inicia Stellaris desde Steam.","Pronto. Ative MyLitleOPT e inicie Stellaris pelo Steam.","完了。MyLitleOPTを有効にし、Steamから起動してください。","완료했습니다. MyLitleOPT를 켜고 Steam으로 시작하세요.","Gotowe. Włącz MyLitleOPT i uruchom Stellaris przez Steam."}},
        {"Setup elevation was declined. The game and registry were not changed.",new string[]{"未获管理员授权。游戏和注册表未更改。","Administratorrechte abgelehnt. Spiel und Registrierung unverändert.","Élévation refusée. Jeu et registre inchangés.","Permiso denegado. El juego y el registro no cambiaron.","Permissão recusada. Jogo e registro inalterados.","権限が拒否されました。ゲームとレジストリに変更はありません。","권한 요청이 거부되었습니다. 게임과 레지스트리는 변경되지 않았습니다.","Odmówiono uprawnień. Gra i rejestr bez zmian."}},
        {"Windows denied write access. Close the launcher. For a protected library, right-click the same command and choose Run as administrator.",new string[]{"Windows拒绝写入。请关闭启动器。若游戏库受保护，请右键选择以管理员身份运行。","Schreibzugriff verweigert. Launcher schließen. Bei geschütztem Ordner per Rechtsklick als Administrator starten.","Écriture refusée. Fermez le lanceur. Pour un dossier protégé, utilisez le clic droit et exécutez en tant qu’administrateur.","Escritura denegada. Cierra el lanzador. En bibliotecas protegidas, haz clic derecho y ejecuta como administrador.","Gravação bloqueada. Feche o inicializador. Em pasta protegida, clique com o botão direito e execute como administrador.","書き込みできません。ランチャーを閉じ、保護された場所では右クリックから管理者として実行してください。","쓰기가 차단되었습니다. 런처를 닫으세요. 보호된 폴더에서는 우클릭 후 관리자 권한으로 실행하세요.","Odmowa zapisu. Zamknij program uruchamiający. W chronionej bibliotece kliknij prawym przyciskiem i uruchom jako administrator."}},
    };
    static string T(string ru,string en) {
        string[] words;
        if(Language175=="l_russian")return ru;
        return Locale175>=0&&Text175.TryGetValue(en,out words)?words[Locale175]:en;
    }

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
    static string Language177(string en,string ru,params string[] others) {
        if(Language175=="l_russian")return ru;
        return Locale175>=0 && Locale175<others.Length ? others[Locale175] : en;
    }
    static string Different177() {
        return Language177(
          "Different stellaris.exe. The launcher checks compatibility at startup. Some features may be unavailable.",
          "Файл stellaris.exe отличается. При запуске загрузчик проверит совместимость. Часть функций может быть недоступна.",
          "stellaris.exe 不同。启动时将检查兼容性，部分功能可能不可用。",
          "Andere stellaris.exe. Prüfung beim Start. Manche Funktionen können fehlen.",
          "stellaris.exe différent. La vérification au lancement peut désactiver certaines fonctions.",
          "stellaris.exe diferente. Se comprobará la compatibilidad al iniciar. Algunas funciones podrían faltar.",
          "stellaris.exe diferente. A verificação na inicialização pode desativar alguns recursos.",
          "stellaris.exe が異なります。起動時に確認し、一部の機能が無効になる場合があります。",
          "stellaris.exe가 다릅니다. 시작 시 호환성을 확인하며 일부 기능을 사용할 수 없을 수 있습니다.",
          "Inny plik stellaris.exe. Przy uruchomieniu część funkcji może zostać wyłączona.");
    }
    // A report match never grants runtime admission. The loader must still
    // verify its independent ABI catalog and check the actual game again.
    const string Reported178="051e30fd356609ce7ab3c9ec51d0a6a3227b46613c8e1664c0dbc4ad170f598a";
    static string ReportNotice178(string actual) {
        return actual!=Reported178 ? Different177() : Language177(
            "Known file reported with Stellaris Checksum Patcher. The launcher will check compatibility at startup.",
            "Этот файл уже встречался с Stellaris Checksum Patcher. При запуске загрузчик проверит совместимость.",
            "此文件与 Stellaris Checksum Patcher 用户报告的文件一致。启动时将检查兼容性。",
            "Datei aus einem Bericht zu Stellaris Checksum Patcher. Kompatibilitätsprüfung beim Start.",
            "Fichier signalé avec Stellaris Checksum Patcher. Compatibilité vérifiée au lancement.",
            "Archivo registrado con Stellaris Checksum Patcher. Se comprobará la compatibilidad al iniciar.",
            "Arquivo relatado com Stellaris Checksum Patcher. A compatibilidade será verificada ao iniciar.",
            "Stellaris Checksum Patcher の報告例と一致します。起動時に互換性を確認します。",
            "Stellaris Checksum Patcher 사용자가 보고한 파일입니다. 시작할 때 호환성을 확인합니다.",
            "Plik zgłoszony z narzędziem Stellaris Checksum Patcher. Zgodność zostanie sprawdzona przy uruchomieniu.");
    }
    static bool Confirm177(string root,string source,string explanation,bool existing) {
        var manifest=Read(Under(source,"release.json"));
        var actual=Hash(Under(root,"stellaris.exe"));
        var match=actual==(string)manifest["game_sha256"];
        var title=T("Установка","Install");
        using(var form=new Form()) {
            form.Text="MyLitleOPT "+(string)manifest["version"];
            form.StartPosition=FormStartPosition.CenterScreen;
            form.FormBorderStyle=FormBorderStyle.FixedDialog;
            form.MinimizeBox=false;form.MaximizeBox=false;
            form.AutoSize=true;form.AutoSizeMode=AutoSizeMode.GrowAndShrink;
            form.AutoScaleMode=AutoScaleMode.Font;
            var panel=new FlowLayoutPanel {AutoSize=true,FlowDirection=FlowDirection.TopDown,WrapContents=false,Padding=new Padding(16)};
            form.Controls.Add(panel);
            foreach(string msg in new[]{root,explanation,match?"":"\n"+ReportNotice178(actual)}) {
                if(msg=="")continue;
                panel.Controls.Add(new Label {Text=msg,UseMnemonic=false,MaximumSize=new System.Drawing.Size(490,0),AutoSize=true,Margin=new Padding(3,3,3,10)});
            }
            var high=new CheckBox {AutoSize=true,Checked=existing,MaximumSize=new System.Drawing.Size(490,0),
                Text=Language177("High priority (optional, may require admin rights)","Высокий приоритет (необязательно, Windows может запросить права администратора)",
                "高优先级（可选，可能需要管理员权限）","Hohe Priorität (optional, ggf. Administratorrechte)","Priorité élevée (facultatif, droits administrateur possibles)",
                "Prioridad alta (opcional, puede requerir permisos de administrador)","Prioridade alta (opcional, pode exigir permissão de administrador)",
                "高優先度（任意、管理者権限が必要な場合あり）","높은 우선순위 (선택 사항, 관리자 권한이 필요할 수 있음)","Wysoki priorytet (opcjonalnie, może wymagać uprawnień administratora)")};
            panel.Controls.Add(high);
            var actions=new FlowLayoutPanel{AutoSize=true,Margin=new Padding(0,12,0,0),WrapContents=false};
            var install=new Button{Text=title,DialogResult=DialogResult.OK,AutoSize=true};
            var cancel=new Button{Text=Language177("Cancel","Отмена","取消","Abbrechen","Annuler","Cancelar","Cancelar","キャンセル","취소","Anuluj"),DialogResult=DialogResult.Cancel,AutoSize=true};
            actions.Controls.Add(install);actions.Controls.Add(cancel);
            panel.Controls.Add(actions);
            form.AcceptButton=install;form.CancelButton=cancel;
            if(form.ShowDialog()!=DialogResult.OK)throw new OperationCanceledException();
            return high.Checked;
        }
    }

    // Whitelist the few fields shown in the diagnostic window. Never copy
    // arbitrary descriptor text, process names, paths or exceptions.
    static void CheckSummary177(List<string> lines,string root,string build,string actual) {
        try {
            var common=Directory.GetParent(root);
            if(common!=null && common.Parent!=null && common.Name.Equals("common",StringComparison.OrdinalIgnoreCase)) {
                var acf=new FileInfo(Under(common.Parent.FullName,"appmanifest_281990.acf"));
                if(acf.Exists && acf.Length<1048576) {
                    var text=File.ReadAllText(acf.FullName);
                    var id=System.Text.RegularExpressions.Regex.Match(text,@"(?im)^\s*""buildid""\s+""([0-9]{1,14})""\s*$");
                    if(id.Success)lines.Add("Steam Build ID    "+id.Groups[1].Value);
                }
            }
        } catch(Exception) { }
        try {
            string dir=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.MyDocuments),"Paradox Interactive","Stellaris");
            var path=new FileInfo(Under(dir,"mylitleopt_compatibility.json"));
            if(!path.Exists || path.Length>1048576)return;
            var report=Read(path.FullName);
            if((string)report["package_build"]!=build || (string)report["game_sha256"]!=actual)return;
            var summary=Obj(report,"summary177");
            string mode=(string)summary["mode"];
            if(!new[]{"exact","reviewed","image_equivalent","selective","awaiting_consent","data_only","off"}.Contains(mode))return;
            if(actual==Reported178 && summary.ContainsKey("profile178")){
                var verdict=summary["profile178"] as string;
                if(verdict=="report_match_verified") {
                    lines.Add("PATCHER PROFILE    VERIFIED");
                    lines.Add("OFF    combat_core, paragon174, shroud174, version marker");
                    if(summary.ContainsKey("indicator") && summary["indicator"] as string=="settings")
                        lines.Add("Settings > Optimization    (+MLOPT) / (+MLOPT*)");
                }
                if(verdict=="report_match_rejected")lines.Add("PATCHER PROFILE    REJECTED");
            }
            int native=Convert.ToInt32(summary["native_eligible"]),groups=Convert.ToInt32(summary["data_groups"]);
            if(native<0 || native>1000 || groups<0 || groups>1000)return;
            lines.Add("LAST CHECK    "+mode+"    "+path.LastWriteTimeUtc.ToString("yyyy-MM-dd HH:mm")+" UTC");
            lines.Add("NATIVE ELIGIBLE    "+native+"      DATA ONLY    "+groups);
            if(report["population_supported"] is bool && !(bool)report["population_supported"])
                lines.Add("RECOVERY UNAVAILABLE    RECOVERY_122_RU_EN.txt");
        } catch(Exception) { }
    }

    // Read-only recognition of a pre-existing launcher which points back to our
    // installed entry. Only these fixed paths are read. Never launch, install
    // or repair the outer program, and never accept a route from a receipt alone.
    const string EventEntry177="./MyLittleEvent/MyLittleEvent.exe";
    static bool EventRoute177(string root,object path) {
        if(!EventEntry177.Equals(path))return false;
        try {
            string directory=Path.GetFullPath(root).TrimEnd(Path.DirectorySeparatorChar);
            var state=Read(Under(directory,"MyLittleEvent/install-state.json"));
            if((string)state["id"]!="MyLittleEvent.Stellaris.Windows" ||
               !directory.Equals(state["game"] as string,StringComparison.OrdinalIgnoreCase) ||
               (string)state["previous_exe"]!=Entry)return false;
            var files=Obj(state,"files");
            foreach(var name in new[]{"MyLittleEvent.exe","runtime/launch_game.py","install.json"}) {
                string f=Under(directory,"MyLittleEvent/"+name);
                if(!File.Exists(f) || (string)Obj(files,f)["sha256"]!=Hash(f))return false;
            }
            var bridge=Read(Under(directory,"MyLittleEvent/install.json"));
            if(!directory.Equals(bridge["game"] as string,StringComparison.OrdinalIgnoreCase) ||
               (string)bridge["previous_exe"]!=Entry ||
               (string)bridge["previous_package_marker"]!="mylitleopt.package.json")return false;
            var raw=Convert.FromBase64String((string)state["original_launcher"]);
            var original=Json.Deserialize<Dict>(Utf8.GetString(raw).TrimStart('\uFEFF'));
            return (string)original["gameId"]=="stellaris" && (string)original["exePath"]==Entry;
        } catch(Exception) {return false;}
    }

    // Offline check. No transaction recovery, log writes, network or elevation.
    // Codes describe installation separately from game build eligibility.
    static int Check177(string source,string root,bool silent) {
        string action="PACKAGE";int code=4;
        string why="Install.cmd";
        var lines=new List<string>();
        try {
            source=Path.GetFullPath(source);root=Path.GetFullPath(root);
            var manifest=Read(Under(source,"release.json"));
            Require((string)manifest["id"]==Id && Convert.ToInt32(manifest["schema"])==1,"Unknown package");
            var files=Obj(manifest,"files");
            string build=PackageBuild(source,manifest,files);
            foreach(var pair in files)
                Require(Hash(Under(source,"payload/"+pair.Key))==(string)pair.Value,"Package content mismatch");
            Require(Hash(Under(source,"MyLitleOPT-Setup.exe"))==(string)files["MyLitleOPT-Setup.exe"],"Setup mismatch");
            var listed=new HashSet<string>(StringComparer.OrdinalIgnoreCase);
            foreach(var row in File.ReadLines(Under(source,"package.sha256"))) {
                Require(row.Length>66 && row.Substring(64,2)=="  ","Invalid checksum list");
                var key=row.Substring(66);
                Require(listed.Add(key) && row.Substring(0,64)==Hash(Under(source,key)),"File hash mismatch");
            }
            Require(listed.Contains("source/Maintenance.cs") && listed.Contains("release.json") &&
                listed.Contains("Check.cmd") && listed.Contains("MyLitleOPT-Setup.exe") &&
                files.Keys.All(k=>listed.Contains("payload/"+k)),"Incomplete checksum list");
            string version=(string)manifest["version"];
            Require(System.Text.RegularExpressions.Regex.IsMatch(version,@"\A[0-9.]{1,64}\z") &&
                System.Text.RegularExpressions.Regex.IsMatch(build,@"\A[a-f0-9]{64}\z"),"Unknown version");
            lines.Add("MyLitleOPT "+version+"   "+build.Substring(0,12));
            lines.Add("PACKAGE_OK    "+files.Count);
            action="GAME_FOLDER";why="Stellaris / launcher-settings.json";
            string actual=Hash(Under(root,"stellaris.exe"));
            bool match=actual==(string)manifest["game_sha256"];
            lines.Add((match?"EXE_MATCH    ":actual==Reported178?"EXE_REPORTED    ":"EXE_DIFFERENT    ")+actual.Substring(0,12));
            if(!match)lines.Add(ReportNotice178(actual));
            CheckSummary177(lines,root,build,actual);
            var cfg=Read(Under(root,Settings));
            Require((string)cfg["gameId"]=="stellaris","Unexpected game");
            string receipt=Managed(root,Receipt);
            if(Directory.Exists(Under(root,Tx))) {
                action="INTERRUPTED";why="Repair.cmd";code=3;
            } else if(!File.Exists(receipt)) {
                action="INSTALL";why="Install.cmd";code=2;
            } else {
                action="REPAIR";why="Repair.cmd";code=3;
                var state=Read(receipt);
                Require((string)state["id"]==Id,"Receipt mismatch");
                bool chain=EventRoute177(root,cfg["exePath"]);
                if(chain)lines.Add("CHAIN_OK    MyLittleEvent -> MyLitleOPT");
                if((string)cfg["exePath"]!=Entry && !chain) {
                    action="LAUNCH_PATH";
                    why=Stock(cfg["exePath"]) || Personal(cfg["exePath"])? "Install.cmd":
                        Language177("Check the other launcher first.","Сначала проверьте настройки другого загрузчика.");
                } else if((string)state["build"]!=build) {
                    action="UPDATE";why="Install.cmd";code=2;
                } else {
                    var installed=Obj(state,"files");
                    Require(installed.Count==files.Count,"Different install");
                    foreach(var pair in files) {
                        Require((string)installed[pair.Key]==(string)pair.Value &&
                            Hash(Managed(root,Folder+"/"+pair.Key))==(string)pair.Value,"Installed file differs");
                    }
                    action="INSTALLED";code=0;
                    why=Language177("Enable MyLitleOPT in the launcher. Launch once to check the selected features.","Включите MyLitleOPT в лаунчере. При запуске мод проверит выбранные функции.",
                      "在启动器中启用 MyLitleOPT。启动时将检查所选功能。","MyLitleOPT im Launcher aktivieren. Prüfung beim Start.","Activez MyLitleOPT dans le lanceur. Vérification au démarrage.",
                      "Activa MyLitleOPT en el lanzador. Se comprobará al iniciar.","Ative MyLitleOPT no inicializador. Verificação ao iniciar.",
                      "ランチャーで MyLitleOPT を有効にしてください。起動時に確認します。","런처에서 MyLitleOPT를 활성화하세요. 시작 시 검사합니다.","Włącz MyLitleOPT w programie uruchamiającym. Sprawdzenie przy starcie.");
                }
            }
        } catch(Exception) {
            if(action=="PACKAGE")why=Language177("Check the Workshop download.","Проверьте файлы загрузки в Workshop.");
        }
        lines.Add(action+"   "+why);
        var text=String.Join(Environment.NewLine,lines);
        Console.WriteLine(text);
        if(!silent)MessageBox.Show(text,"MyLitleOPT",MessageBoxButtons.OK,code==0?MessageBoxIcon.Information:MessageBoxIcon.Warning);
        return code;
    }

    static Dict PriorityPreference(Dict state,bool manualInstall,bool selected) {
        Dict previous=state!=null && state.ContainsKey("priority_preference")?Obj(state,"priority_preference"):null;
        Guid parsed;
        if(previous!=null && !manualInstall) {
            Require(Convert.ToInt32(previous["schema"])==1 && previous["enabled"] is bool &&
                Guid.TryParseExact((string)previous["generation"],"N",out parsed),"Invalid priority preference; run Install.cmd");
        }
        if(!manualInstall && previous!=null) return new Dict(previous);
        bool enabled=manualInstall && selected;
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
        bool selected=false;
        if(!yes) {
            var explanation=T("Компоненты и частный Python находятся в папке MyLitleOPT. Изменяется основной путь запуска в launcher-settings.json. Высокий приоритет необязателен: отказ в правах администратора при его включении не отменяет установку. При удалении восстанавливается прежнее значение реестра, если его не меняли вручную. Закройте игру и лаунчер. Продолжить?",
              "The components and private Python live inside MyLitleOPT. Setup updates launcher-settings.json. High priority is optional: declining administrator permission to enable it does not cancel installation. Uninstall restores the previous registry value unless changed manually. Close the game and launcher. Continue?");
            if(action=="install") {
                bool wasEnabled=false;
                if(File.Exists(receipt)) {
                    var existing=Read(receipt);
                    wasEnabled=existing.ContainsKey("priority_preference") && (bool)Obj(existing,"priority_preference")["enabled"];
                }
                selected=Confirm177(root,source,explanation,wasEnabled);
            } else if(MessageBox.Show(title+" MyLitleOPT\n\n"+root+"\n\n"+populationWarning+explanation,
                "MyLitleOPT",MessageBoxButtons.OKCancel,MessageBoxIcon.Information)!=DialogResult.OK)
                    throw new OperationCanceledException();
        }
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
                    Require(previousEntry || (state!=null && ((string)current["exePath"]==Entry ||
                            EventRoute177(root,current["exePath"]))),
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
                    var preference=PriorityPreference(state,action=="install" && !yes,selected);
                    priorityReceipt=state!=null && state.ContainsKey("priority_registry")?Obj(state,"priority_registry"):null;
                    bool undoPriority=action=="install" && !yes && !(bool)preference["enabled"] && priorityReceipt!=null;
                    if((bool)preference["enabled"]) priority=PreparePriority(state,false,out priorityReceipt);
                    else if(undoPriority) priority=PreparePriority(state,true,out priorityReceipt);
                    fresh["priority_registry"]=priorityReceipt;
                    fresh["priority_preference"]=preference;
                    var receiptChange=new Change{Rel=Receipt,Bytes=Encode(fresh)};
                    // A declined restoration keeps the previous receipt intact.
                    // Declining a new priority increase never blocks the install.
                    if(!undoPriority) priorityDeclined=()=>{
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
            if(args.Length==0) {
                var own=AppDomain.CurrentDomain.BaseDirectory;
                Require(File.Exists(Under(own,"release.json")),"Please run Install.cmd from the Workshop folder.");
                args=new[]{"install",own};
            }
            if(args.Length>=2 && args[0]=="check") {
                string where=args.Length>=3 && args[2]!="--yes"?args[2]:FindGame(args[1]);
                return Check177(args[1],where,yes);
            }
            Require(args.Length>=2 && new[]{"install","repair","uninstall"}.Contains(args[0]),"Usage: setup install|repair|uninstall package [game] [--yes]");
            string root=args.Length>=3 && args[2]!="--yes"?args[2]:FindGame(args[1]);
            Execute(args[0],args[1],root,yes);
            string done=args[0]=="uninstall"?T("MyLitleOPT удалён. Можно запускать Stellaris.","MyLitleOPT removed. You can launch Stellaris."):
                T("Готово. Включите MyLitleOPT в наборе модов и запускайте Stellaris через Steam.","Ready. Enable MyLitleOPT in your playset and start Stellaris through Steam.");
            if(!yes && args[0]!="uninstall" && File.Exists(Under(args[1],"release.json")) &&
                Hash(Under(root,"stellaris.exe"))!=(string)Read(Under(args[1],"release.json"))["game_sha256"])
                done+="\n\n"+ReportNotice178(Hash(Under(root,"stellaris.exe")));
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
