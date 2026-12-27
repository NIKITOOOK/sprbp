using System;
using System.Windows.Forms;

namespace Lab2_CalcDateLocale
{
    internal static class Program
    {
        [STAThread]
        static void Main()//Включает визуальные стили Windows и запускает MainForm
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new MainForm());
        }
    }
}
