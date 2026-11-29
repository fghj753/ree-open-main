/* --------------------------------- ABOUT -------------------------------------
Obfuscate - Compile-time string obfuscation for C++11/14
----------------------------------------------------------------------------- */
#include <cstddef>
#include <string>
#include <type_traits>

#ifndef AY_OBFUSCATE_DEFAULT_KEY
#define AY_OBFUSCATE_DEFAULT_KEY 0x9E3779B97F4A7C15ULL
#endif

namespace ay
{
    using size_type = unsigned long long;
    using key_type = unsigned long long;

    // Generate key at compile time
    constexpr key_type generate_key(key_type seed)
    {
        key_type key = seed;
        key = (key >> 33) ^ key;
        key = key * 0xff51afd7ed558ccdULL;
        key = (key >> 33) ^ key;
        key = key * 0xc4ceb9fe1a85ec53ULL;
        key = (key >> 33) ^ key;
        key = key | 0x0101010101010101ULL;
        return key;
    }

    // Helper for XOR
    inline char xor_char(char c, key_type key, size_type index)
    {
        return static_cast<char>(c ^ static_cast<char>(key >> ((index % 8) * 8)));
    }

    // Compile-time string storage
    template <size_type N, key_type KEY>
    class obfuscator
    {
    private:
        char m_data[N];

    public:
        obfuscator(const char* data)
        {
            for (size_type i = 0; i < N; i++)
            {
                m_data[i] = xor_char(data[i], KEY, i);
            }
        }

        const char* data() const { return m_data; }
        size_type size() const { return N; }
    };

    // Runtime handler
    template <size_type N, key_type KEY>
    class obfuscated_data
    {
    private:
        char m_data[N];
        bool m_encrypted;

    public:
        obfuscated_data(const obfuscator<N, KEY>& obf)
                : m_encrypted(true)
        {
            for (size_type i = 0; i < N; i++)
                m_data[i] = obf.data()[i];
        }

        ~obfuscated_data()
        {
            for (size_type i = 0; i < N; i++)
                m_data[i] = 0;
        }

        operator char*()
        {
            if (m_encrypted)
            {
                for (size_type i = 0; i < N; i++)
                    m_data[i] = xor_char(m_data[i], KEY, i);
                m_encrypted = false;
            }
            return m_data;
        }

        operator std::string()
        {
            if (m_encrypted)
            {
                for (size_type i = 0; i < N; i++)
                    m_data[i] = xor_char(m_data[i], KEY, i);
                m_encrypted = false;
            }
            return std::string(m_data, N - 1);
        }
    };

    // Factory function - with explicit return type
    template <size_type N, key_type KEY = AY_OBFUSCATE_DEFAULT_KEY>
    inline obfuscator<N, KEY> make_obfuscator(const char(&data)[N])
    {
        return obfuscator<N, KEY>(data);
    }
}

// Macros
#define OBFUSCATE(data) OBFUSCATE_KEY(data, AY_OBFUSCATE_DEFAULT_KEY)

#define OBFUSCATE_KEY(data, key) \
    []() -> ay::obfuscated_data<sizeof(data)/sizeof(data[0]), key>& { \
        static_assert(sizeof(key) == 8, "key must be 64-bit"); \
        constexpr size_t n = sizeof(data)/sizeof(data[0]); \
        static ay::obfuscated_data<n, key> obfuscated_data( \
            ay::make_obfuscator<n, key>(data) \
        ); \
        return obfuscated_data; \
    }()