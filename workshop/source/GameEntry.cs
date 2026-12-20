using System;
using System.IO;
using System.Diagnostics;
using System.Linq;
using System.Windows.Forms;

class GameEntry {
    // Windows CommandLineToArgvW escaping, including trailing backslashes.
    static string Quote(string arg) {
        var s=new System.Text.StringBuilder("\""); int slashes=0;
        foreach(char c in arg) {
            if(c=='\\') { slashes++; continue; }
            s.Append('\\',c=='"'?slashes*2+1:slashes); slashes=0; s.Append(c);
        }
        return s.Append('\\',slashes*2).Append('"').ToString();
    }
    [STAThread] static int Main(string[] args) {
        try {
            string home=AppDomain.CurrentDomain.BaseDirectory.TrimEnd(Path.DirectorySeparatorChar);
            string py=Path.Combine(home,"python","pythonw.exe");
            var all=new[]{"-I","-B",Path.Combine(home,"runtime","launch_game.py")}.Concat(args);
            var start=new ProcessStartInfo(py,String.Join(" ",all.Select(Quote))) {
                WorkingDirectory=Directory.GetParent(home).FullName, UseShellExecute=false
            };
            using(var p=Process.Start(start)){p.WaitForExit();return p.ExitCode;}
        } catch(Exception e) {
            MessageBox.Show(e.Message+"\nMyLitleOPT: Repair.cmd","MyLitleOPT",MessageBoxButtons.OK,MessageBoxIcon.Error);return 1;
        }
    }
}
