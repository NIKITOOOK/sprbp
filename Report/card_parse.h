// Разбор того, что приходит от ридера на сторону компьютера.
#include <string>
#include <vector>

struct CardData {
    std::string track[3];   // содержимое дорожек без SS и ES
    bool        error[3] = {false, false, false};
    bool        present[3] = {false, false, false};
};

// 1) Строка от RS-232-ридера или от ридера-клавиатуры:
//    %<дорожка 1>?;<дорожка 2>?+<дорожка 3>?
//    Конец сообщения — <CR>; в эту функцию он уже не попадает.
//    Ошибка чтения дорожки передаётся буквой E на месте данных: ";E?"
inline CardData ParseLine(const std::string& s)
{
    CardData c;
    size_t i = 0;
    while (i < s.size()) {
        int t = (s[i] == '%') ? 0 : (s[i] == ';') ? 1 : (s[i] == '+') ? 2 : -1;
        size_t end = s.find('?', i);
        if (t < 0 || end == std::string::npos) break;   // не по формату
        std::string body = s.substr(i + 1, end - i - 1);
        c.present[t] = true;
        if (body == "E") c.error[t] = true; else c.track[t] = body;
        i = end + 1;
    }
    return c;
}

// 2) Input Report от USB HID ридера MagTek (P/N 99875191): 337 байт.
//    0..2 — статусы дорожек (бит 0 = ошибка), 3..5 — длины, 6 — тип карты,
//    7..116, 117..226, 227..336 — данные дорожек по 110 байт.
inline CardData ParseHidReport(const unsigned char* r)
{
    CardData c;
    for (int t = 0; t < 3; ++t) {
        c.error[t] = (r[t] & 0x01) != 0;
        unsigned len = r[3 + t];
        if (len > 110) len = 110;
        c.present[t] = len > 0;
        const char* p = (const char*)r + 7 + 110 * t;
        std::string raw(p, len);                 // вместе с SS и ES
        if (len >= 2) c.track[t] = raw.substr(1, len - 2);
    }
    return c;
}

// Поля внутри дорожки разделяет Field Separator: '^' на дорожке 1, '=' на дорожках 2 и 3.
inline std::vector<std::string> SplitFields(const std::string& body, char fs)
{
    std::vector<std::string> out; size_t a = 0, b;
    while ((b = body.find(fs, a)) != std::string::npos) {
        out.push_back(body.substr(a, b - a));
        a = b + 1;
    }
    out.push_back(body.substr(a));
    return out;
}
