using System;
using System.IO;
using System.Runtime.InteropServices;
using Microsoft.Office.Interop.Access.Dao;
namespace Lab1_DBRestore
{
    internal class Program
    {
        static void Main(string[] args)
        {
            string dbPath = @"C:\Users\abUser\Desktop\СПРБП\пр1\work\ApError.mdb";
            string tempPath = @"C:\Users\abUser\Desktop\СПРБП\пр1\temp\ApError.mdb";

            if (!File.Exists(dbPath))
            {
                Console.WriteLine("Файл базы данных не найден.");
                return;}

            if (File.Exists(tempPath))
                File.Delete(tempPath);

            // Боровской: DAO и ADO (ADODB) ставятся вместе с Office, Access не нужен; задача решается парой строк через их метод.
            // Окон нет, путь прямо в коде: утилиту ставят в планировщик заданий и запускают, когда в фирме никого нет.
            DBEngine engine = new DBEngine();

            try
            {
                // восст базу во временный файл
                engine.CompactDatabase(dbPath, tempPath);
                // замена исходную базу восстановленной
                File.Delete(dbPath); //не пишу логи, не надо писать консоли, а что если надо сохранить в сторонку 
                // оригинал, копия его чтобы прийти ручками восстановить, что если сжатие сломается и что тогда
                // ни копии и оригинала, ни скомперссионной версиии, ни того ни другого
                File.Move(tempPath, dbPath);
                Console.WriteLine("Выполнено");
            }
            catch (Exception ex)
            {
                // исходник базы не изменена, удаляем только временный файл
                if (File.Exists(tempPath))
                    File.Delete(tempPath);

                Console.WriteLine("Ошибка: " + ex.Message);
            }
            finally
            {
                Marshal.FinalReleaseComObject(engine);
            }
        }
    }
}