#include "card_parse.h"
#include <cstdio>
#include <cstring>
static void show(const char* title, const CardData& c) {
    printf("%s\n", title);
    for (int t = 0; t < 3; ++t)
        printf("  track %d: %s\n", t + 1, !c.present[t] && !c.error[t] ? "(no data)" : c.error[t] ? "READ ERROR" : c.track[t].c_str());
}
int main() {
    // Примеры из MagTek P/N 99875094, с. 9
    CardData a = ParseLine("%B123^Smith/Joann^9812101000?;112222333333444444444?");
    show("RS-232, good read:", a);
    auto f = SplitFields(a.track[0], '^');
    printf("  track 1 fields: [%s] [%s] [%s]\n", f[0].c_str(), f[1].c_str(), f[2].c_str());
    show("RS-232, track 2 bad:", ParseLine("%11111111111111111111?;E?+3333333333333333333?"));
    // HID: собираем отчёт так, как он описан в MagTek P/N 99875191, с. 15-17
    unsigned char r[337]; memset(r, 0, sizeof r);
    const char* t1 = "%B123^SMITH/JOANN^9812101000?"; const char* t2 = ";112222333333444444444?";
    r[0] = 0; r[1] = 0; r[2] = 1;                 // дорожка 3 — ошибка декодирования
    r[3] = (unsigned char)strlen(t1); r[4] = (unsigned char)strlen(t2); r[5] = 0; r[6] = 0;
    memcpy(r + 7, t1, strlen(t1)); memcpy(r + 117, t2, strlen(t2));
    CardData h = ParseHidReport(r);
    show("USB HID report:", h);
    auto g = SplitFields(h.track[1], '=');
    printf("  track 2 fields: [%s] [%s]\n", g[0].c_str(), g.size() > 1 ? g[1].c_str() : "");
}
