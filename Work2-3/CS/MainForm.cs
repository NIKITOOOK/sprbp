using System;
using System.Globalization;
using System.Windows.Forms;

namespace Lab2_CalcDateLocale
{
    // Названия дней и месяцев берем у Windows через CultureInfo (региональные настройки системы):
    // CultureInfo.CurrentCulture.DateTimeFormat, методы GetDayName и GetMonthName
    // CurrentCulture задаётся один раз при создании потока (Win32 GetUserDefaultLCID) и дальше хранится,
    // Боровской: на C++ эта задача - много кода, на C# - несколько строк: правильно подобранный инструмент.
    // Культуру не задаём, берётся по умолчанию; после смены языка системы приложение надо перезапустить.
    public partial class MainForm : Form
    {
        public MainForm()
        {
            InitializeComponent();
        }

        // при открытии окна показываем сегодняшнюю дату
        private void MainForm_Load(object sender, EventArgs e)
        {
            DateTimeFormatInfo f = CultureInfo.CurrentCulture.DateTimeFormat;
            DateTime today = DateTime.Now;
            //месяц в родительном п. MonthGenitiveNames; GetMonthName в именительном. Для языков без падежей массивы совпадают
            string day = CultureInfo.CurrentCulture.TextInfo.ToTitleCase(f.GetDayName(today.DayOfWeek));
            txtNow.Text = day + " " + today.ToString("dd") + " " + f.MonthGenitiveNames[today.Month /*- 1*/] + " " + today.Year;
        }

        // кнопка Calculate (Enter)
        private void btnCalc_Click(object sender, EventArgs e)
        {
            DateTimeFormatInfo f = CultureInfo.CurrentCulture.DateTimeFormat;
            int days;
            int.TryParse(txtDays.Text, out days);// не число -> 0
            // при false TryParse гарантированно кладет в days 0 поэтому результат не проверяем;
            // «abc», пустую строку, «5,5» число больше int тоже false -> 0, как GetDlgItemInt в C++ версии
            DateTime today = DateTime.Now;//это 64-битное число: количество тиков по 100 нсы, в 32бит 10000 лет не лезет
            DateTime date;
            try
            {
                date = today.AddDays(days);// прибавляет дни к сегодняшней дате
            }
            catch (ArgumentOutOfRangeException)
            // DateTime хранит даты с 1 января 0001 по 31 декабря 9999,
            // исключение (только при огромном вводе), и ловим только конкретный тип, а не все подряд (Рихтер, 540-542)
            // Границы проверяет сам .NET (из исходника DateTime.cs): AddDays(double) -> Add(value, 86400000):
            // если дней больше +-3 652 059, сразу ArgumentOutOfRangeException;
            // иначе AddTicks: value > MaxTicks - ticks || value < -ticks (MaxTicks = 3155378975999999999, MinTicks = 0)
            // -> то же исключение. Проверка без сложения, поэтому переполнения, как в C++, нет
            {
                date = today;// возвращаем
            }

            string day = CultureInfo.CurrentCulture.TextInfo.ToTitleCase(f.GetDayName(date.DayOfWeek));
            txtResult.Text = day + " " + date.ToString("dd") + " " + f.MonthGenitiveNames[date.Month - 1] + " " + date.Year;
        }

        // Esc
        private void MainForm_KeyDown(object sender, KeyEventArgs e)
        {
            if (e.KeyCode == Keys.Escape)
                Close();
        }
    }
}
