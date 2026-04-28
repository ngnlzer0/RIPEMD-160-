#include <cstdint>
#include <iostream>
#include <vector>
#include <string>
#include <iomanip>
#include <sstream>
#include <cstring>

class RIPEMD160 {
private:
    uint32_t h[5];
    uint64_t length;
    uint8_t buffer[64];
    size_t buffer_len;

    // Зсув вліво
    static inline uint32_t ROL(uint32_t x, uint32_t n) {
        return (x << n) | (x >> (32 - n));
    }

    // Нелінійні функції
    static inline uint32_t F1(uint32_t x, uint32_t y, uint32_t z) { return x ^ y ^ z; }
    static inline uint32_t F2(uint32_t x, uint32_t y, uint32_t z) { return (x & y) | (~x & z); }
    static inline uint32_t F3(uint32_t x, uint32_t y, uint32_t z) { return (x | ~y) ^ z; }
    static inline uint32_t F4(uint32_t x, uint32_t y, uint32_t z) { return (x & z) | (y & ~z); }
    static inline uint32_t F5(uint32_t x, uint32_t y, uint32_t z) { return x ^ (y | ~z); }

    void processBlock(const uint8_t* block) {
        uint32_t X[16];
        for (int i = 0; i < 16; ++i) {
            X[i] = (uint32_t)block[i * 4] |
                   ((uint32_t)block[i * 4 + 1] << 8) |
                   ((uint32_t)block[i * 4 + 2] << 16) |
                   ((uint32_t)block[i * 4 + 3] << 24);
        }

        uint32_t aL = h[0], bL = h[1], cL = h[2], dL = h[3], eL = h[4];
        uint32_t aR = h[0], bR = h[1], cR = h[2], dR = h[3], eR = h[4];

        // Таблиці індексів слів (зліва та справа)
        const int RL[80] = {
            0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,
            7,4,13,1,10,6,15,3,12,0,9,5,2,14,11,8,
            3,10,14,4,9,15,8,1,2,7,0,6,13,11,5,12,
            1,9,11,10,0,8,12,4,13,3,7,15,14,5,6,2,
            4,0,5,9,7,12,2,10,14,1,3,8,11,6,15,13
        };
        const int RR[80] = {
            5,14,7,0,9,2,11,4,13,6,15,8,1,10,3,12,
            6,11,3,7,0,13,5,10,14,15,8,12,4,9,1,2,
            15,5,1,3,7,14,6,9,11,8,12,2,10,0,4,13,
            8,6,4,1,3,11,15,0,5,12,2,13,9,7,10,14,
            12,15,10,4,1,5,8,7,6,2,13,14,0,3,9,11
        };

        // Таблиці зсувів (зліва та справа)
        const int SL[80] = {
            11,14,15,12,5,8,7,9,11,13,14,15,6,7,9,8,
            7,6,8,13,11,9,7,15,7,12,15,9,11,7,13,12,
            11,13,6,7,14,9,13,15,14,8,13,6,5,12,7,5,
            11,12,14,15,14,15,9,8,9,14,5,6,8,6,5,12,
            9,15,5,11,6,8,13,12,5,12,13,14,11,8,5,6
        };
        const int SR[80] = {
            8,9,9,11,13,15,15,5,7,7,8,11,14,14,12,6,
            9,13,15,7,12,8,9,11,7,7,12,7,6,15,13,11,
            9,7,15,11,8,6,6,14,12,13,5,14,13,13,7,5,
            15,5,8,11,14,14,6,14,6,9,12,9,12,5,15,8,
            8,5,12,9,12,5,14,6,8,13,6,5,15,13,11,11
        };

        // Константи
        const uint32_t KL[5] = {0x00000000, 0x5A827999, 0x6ED9EBA1, 0x8F1BBCDC, 0xA953FD4E};
        const uint32_t KR[5] = {0x50A28BE6, 0x5C4DD124, 0x6D703EF3, 0x7A6D76E9, 0x00000000};

        // Головний цикл з 80 раундів
        for (int i = 0; i < 80; ++i) {
            int round = i / 16;
            
            // Ліва гілка
            uint32_t fL;
            if (round == 0) fL = F1(bL, cL, dL);
            else if (round == 1) fL = F2(bL, cL, dL);
            else if (round == 2) fL = F3(bL, cL, dL);
            else if (round == 3) fL = F4(bL, cL, dL);
            else fL = F5(bL, cL, dL);

            uint32_t TL = ROL(aL + fL + X[RL[i]] + KL[round], SL[i]) + eL;
            aL = eL; eL = dL; dL = ROL(cL, 10); cL = bL; bL = TL;

            // Права гілка
            uint32_t fR;
            if (round == 0) fR = F5(bR, cR, dR);
            else if (round == 1) fR = F4(bR, cR, dR);
            else if (round == 2) fR = F3(bR, cR, dR);
            else if (round == 3) fR = F2(bR, cR, dR);
            else fR = F1(bR, cR, dR);

            uint32_t TR = ROL(aR + fR + X[RR[i]] + KR[round], SR[i]) + eR;
            aR = eR; eR = dR; dR = ROL(cR, 10); cR = bR; bR = TR;
        }

        // Об'єднання результатів
        uint32_t T = h[1] + cL + dR;
        h[1] = h[2] + dL + eR;
        h[2] = h[3] + eL + aR;
        h[3] = h[4] + aL + bR;
        h[4] = h[0] + bL + cR;
        h[0] = T;
    }

public:
    RIPEMD160() {
        reset();
    }

    void reset() {
        h[0] = 0x67452301;
        h[1] = 0xEFCDAB89;
        h[2] = 0x98BADCFE;
        h[3] = 0x10325476;
        h[4] = 0xC3D2E1F0;
        length = 0;
        buffer_len = 0;
    }

    void update(const uint8_t* data, size_t len) {
        for (size_t i = 0; i < len; ++i) {
            buffer[buffer_len++] = data[i];
            if (buffer_len == 64) {
                processBlock(buffer);
                buffer_len = 0;
            }
        }
        length += len * 8; // Зберігаємо довжину у бітах
    }

    void update(const std::string& data) {
        update(reinterpret_cast<const uint8_t*>(data.c_str()), data.length());
    }

    std::string hexdigest() {
        uint8_t final_buffer[64];
        std::memcpy(final_buffer, buffer, buffer_len);
        
        // Додаємо біт '1' (0x80)
        final_buffer[buffer_len++] = 0x80;

        // Якщо місця для довжини (8 байт) не вистачає, заповнюємо нулями та обробляємо
        if (buffer_len > 56) {
            std::memset(final_buffer + buffer_len, 0, 64 - buffer_len);
            processBlock(final_buffer);
            buffer_len = 0;
        }

        // Доповнюємо нулями до 56 байт
        std::memset(final_buffer + buffer_len, 0, 56 - buffer_len);

        // Додаємо оригінальну довжину повідомлення (64-бітне ціле, Little Endian)
        for (int i = 0; i < 8; ++i) {
            final_buffer[56 + i] = (length >> (i * 8)) & 0xFF;
        }

        processBlock(final_buffer);

        // Форматуємо результат у hex-рядок
        std::stringstream ss;
        for (int i = 0; i < 5; ++i) {
            for (int j = 0; j < 4; ++j) {
                ss << std::hex << std::setw(2) << std::setfill('0') 
                   << ((h[i] >> (j * 8)) & 0xFF);
            }
        }
        return ss.str();
    }
};

int main(int argc, char* argv[]) {
    // Перевіряємо, чи передав користувач хоча б один аргумент
    // argv[0] - це завжди ім'я самої програми (наприклад, ./main)
    // Тому наші власні параметри починаються з argv[1]
    if (argc < 2) {
        std::cerr << "Помилка: Ви не передали текст для хешування.\n";
        std::cerr << "Використання: " << argv[0] << " \"ваш текст тут\"\n";
        return 1; // Завершуємо програму з кодом помилки
    }

    // Беремо перший переданий параметр
    std::string input_text = argv[1];

    // Створюємо екземпляр нашого хешера
    RIPEMD160 hasher;
    hasher.update(input_text);
    std::string hash = hasher.hexdigest();

    std::cout << "Текст: \"" << input_text << "\"\n";
    std::cout << "Хеш:   " << hash << "\n";

    return 0; // Успішне завершення
}
