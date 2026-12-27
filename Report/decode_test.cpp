// Проверка: функции декодирования из magstripelib (MagStripe.cpp, MIT, C. Rodrigues),
// перенесённые на ПК без изменений логики, на примерах из MagTek P/N 99875148.
#include <cstdio>
#include <cstring>
#include <string>

#define BIT_BUFFER_LEN 800
static unsigned char bits[BIT_BUFFER_LEN / 8];
static short num_bits = 0;

static void bits_set(short index, bool bit) {
    unsigned char *b = &bits[index / 8];
    unsigned char m = 1 << (index % 8);
    *b = bit ? (*b | m) : (*b & ~m);
}
static bool bits_get(short index) { return bits[index / 8] & (1 << (index % 8)); }

static unsigned char track = 2;

static void reverse_bits() {
    for (short i = 0; i < num_bits / 2; i++) {
        bool b = bits_get(i);
        bits_set(i, bits_get(num_bits - i - 1));
        bits_set(num_bits - i - 1, b);
    }
}
static bool verify_parity(unsigned char c) {
    unsigned char parity = 0;
    for (unsigned char i = 0; i < 8; i++) parity += (c >> i) & 1;
    return parity % 2 != 0;               // нечётное число единиц
}
static bool verify_lrc(short start, short length) {
    unsigned char parity_bit = (track == 1 ? 7 : 5);
    for (short i = 0; i < (parity_bit - 1); i++) {
        short parity = 0;
        for (short j = i; j < length; j += parity_bit) parity += bits_get(start + j);
        if (parity % 2 != 0) return false; // по столбцу должно быть чётное число единиц
    }
    return true;
}
static short find_sentinel(unsigned char pattern) {
    unsigned char bit_accum = 0;
    unsigned char bit_length = (track == 1 ? 7 : 5);
    for (short i = 0; i < num_bits; i++) {
        bit_accum >>= 1;
        bit_accum |= bits_get(i) << (bit_length - 1);
        if (bit_accum == pattern) return i - (bit_length - 1);
    }
    return -1;
}
static short decode_bits(char *data, unsigned char size) {
    short bit_count = 0; unsigned char chars = 0; unsigned char bit_accum = 0;
    unsigned char bit_length = (track == 1 ? 7 : 5);
    short bit_start = find_sentinel(track == 1 ? 0x45 : 0x0b);
    if (bit_start < 0) return -1;
    for (short i = bit_start; i < num_bits; i++) {
        bit_accum >>= 1;
        bit_accum |= (bits_get(i) << (bit_length - 1));
        bit_count++;
        if (bit_count % bit_length == 0) {
            if (chars >= size) return -1;
            if (bit_accum == 0) break;
            if (!verify_parity(bit_accum)) return -1;
            bit_accum &= ~(1 << (bit_length - 1));
            data[chars] = bit_accum + (track == 1 ? 0x20 : 0x30);
            chars++;
            bit_accum = 0;
        }
    }
    data[chars] = '\0';
    if (data[chars - 2] != '?') return -1;
    if (!verify_lrc(bit_start, chars * bit_length)) return -1;
    return chars;
}

static void load(const std::string &s) {       // строка из '0'/'1' в порядке следования по дорожке
    memset(bits, 0, sizeof bits); num_bits = 0;
    for (char c : s) if (c == '0' || c == '1') bits_set(num_bits++, c == '1');
}
static void run(const char *name, unsigned char trk, std::string stream, bool reversed) {
    track = trk;
    if (reversed) stream = std::string(stream.rbegin(), stream.rend());
    load(stream);
    char out[120]; const char *dir = "forward";
    short n = decode_bits(out, sizeof out - 1);
    if (n < 0) { reverse_bits(); n = decode_bits(out, sizeof out - 1); dir = "backward"; }
    if (n < 0) printf("%-34s -> ERROR\n", name);
    else printf("%-34s -> \"%s\" (%d chars, %s)\n", name, out, n, dir);
}
int main() {
    std::string z22(22, '0'), z62(62, '0');
    // MagTek 99875148, с. 5: сообщение "123" на дорожке 2
    std::string t2 = z22 + "11010" "10000" "01000" "11001" "11111" "00100" + z22;
    // MagTek 99875148, с. 3: сообщение "AT3" на дорожке 1
    std::string t1 = z62 + "1010001" "1000011" "0010110" "1100100" "1111100" "0011100" + z62;
    run("Track 2 \"123\", forward swipe", 2, t2, false);
    run("Track 2 \"123\", reverse swipe", 2, t2, true);
    run("Track 1 \"AT3\", forward swipe", 1, t1, false);
    run("Track 1 \"AT3\", reverse swipe", 1, t1, true);
    // один испорченный бит в символе "2" -> ошибка чётности
    std::string bad = t2; bad[22 + 5 + 5 + 0] = '1';
    run("Track 2, one flipped bit", 2, bad, false);
    // два испорченных бита в одном символе: parity не видит, LRC ловит
    std::string bad2 = t2; bad2[22 + 10 + 0] = '1'; bad2[22 + 10 + 2] = '1';
    run("Track 2, two flipped bits in char", 2, bad2, false);
    // четыре бита «прямоугольником»: два символа, одни и те же два столбца
    std::string bad4 = t2; for (int ch : {1, 2}) for (int col : {2, 3}) { char &c = bad4[22 + ch * 5 + col]; c = (c == '0' ? '1' : '0'); }
    run("Track 2, 4 flipped bits (rectangle)", 2, bad4, false);
    return 0;
}
