///////////////////////////////////////////////////////////////////////
// StringHelperss.h
//
//  Copyright 11/28/2006 Edgar Glowacki.
//
//  Maintained by: Edgar
//
//  NOTES:
//      String utilities and helper functions.
//
//
//  #include "StringHelpers.h"
//
//////////////////////////////////////////////////////////////////////
//! \file
#pragma once

#include "Base.h"
#include "MathFacade.h"
#include "Streams/Buffers.h"
#include "Streams/Guid.h"
#include "Meta/CompilerAlgo.h"
#include "magic_enum/magic_enum.hpp"

#include <algorithm>
#include <charconv>
#include <sstream>
#include <vector>


namespace yaget
{
    namespace conv
    {
        //----------------------------------------------------------------------------------------------------------------------------------
        inline void ReplaceAll(std::string& str, const std::string& from, const std::string& to)
        {
            if (from.empty())
            {
                return;
            }

            size_t start_pos = 0;
            while ((start_pos = str.find(from, start_pos)) != std::string::npos)
            {
                str.replace(start_pos, from.length(), to);
                start_pos += to.length(); // In case 'to' contains 'from', like replacing 'x' with 'yx'
            }
        }

        //----------------------------------------------------------------------------------------------------------------------------------
        inline std::string ReplaceString(std::string source, const std::string& search, const std::string& replace)
        {
            size_t pos = 0;
            while ((pos = source.find(search, pos)) != std::string::npos)
            {
                source.replace(pos, search.length(), replace);
                pos += replace.length();
            }

            return source;
        }

        //----------------------------------------------------------------------------------------------------------------------------------
        template <typename T>
        inline std::string ToThousandsSep(T value)
        {
            struct thousands_sep : std::numpunct<char>
            {
                char do_thousands_sep() const override { return ','; }      // separate with commas
                std::string do_grouping() const override { return "\3"; }   // groups of 3 digits
                static void imbue(std::ostream &os)
                {
                    os.imbue(std::locale(os.getloc(), new thousands_sep));
                }
            };

            std::stringstream ss;
            thousands_sep::imbue(ss);
            ss << value;
            return ss.str();
        }

        inline std::string ToBool(bool value)
        {
            return value ? "True" : "False";
        }

        // Convert wide Unicode String to UTF8 string
        std::string wide_to_utf8(const wchar_t* wstr);
        // Convert an UTF8 string to a wide Unicode String
        std::wstring utf8_to_wide(const std::string &str);

        //----------------------------------------------------------------------------------------------------------------------------------
        template<typename T>
        std::string Combine(const T& values, const char* delimiter);

        //----------------------------------------------------------------------------------------------------------------------------------
        // convert ascii into number representation
        template <typename T>
        T AtoN(std::string_view v)
        {
            T result = 0;
            if (!v.empty())
            {
                while (!v.empty() && *v.begin() == ' ') { v.remove_prefix(1); }
                if (!v.empty())
                {
                    const auto res = std::from_chars(v.data(), v.data() + v.size(), result);
                    YLOG_CWARNING("CORE", res.ec == std::errc(), "String conversion from: '%s' to type: '%s' failed with error code: '%d'.", std::string(v).c_str(), meta::type_name_v<T>().c_str(), res.ec);
                }
            }

            return result;
        }


        template <typename T>
        T AtoN(const char* value)
        {
            return value ? AtoN<T>(std::string_view{value}) : T{};
        }

        // specialized for bool
        template <>
        inline bool AtoN<bool>(std::string_view value)
        {
            bool result = false;
            if (!value.empty())
            {
                result = value[0] == '1' || value[0] == 't' || value[0] == 'T';
            }

            return result;
        }

        template <>
        inline bool AtoN<bool>(const char* value)
        {
            return value ? AtoN<bool>(std::string_view{value}) : false;
        }


        //----------------------------------------------------------------------------------------------------------------------------------
        typedef struct unused_marker
        {
            bool operator==(const unused_marker& /*other*/) const
            {
                return true;
            }
        } unused_marker_t;

        //----------------------------------------------------------------------------------------------------------------------------------
        // forward declarations
        template<typename T>
        std::string ToString(const T& value);

        template<typename T>
        T FromString(const char* value);

        //----------------------------------------------------------------------------------------------------------------------------------
        template <typename T>
        struct Convertor;

        //----------------------------------------------------------------------------------------------------------------------------------
        inline std::string ToLower(const std::string& source)
        {
            std::string value(source.size(), ' ');
            std::ranges::transform(source, value.begin(), [](const char& v)
            {
                return static_cast<char>(::tolower(v));
            });
            return value;
        }

        //----------------------------------------------------------------------------------------------------------------------------------
        inline std::string ToUpper(const std::string& source)
        {
            std::string value(source.size(), ' ');
            std::ranges::transform(source, value.begin(), [](const char& v)
            {
                return static_cast<char>(::toupper(v));
            });
            return value;
        }

        inline std::string& LeftTrim(std::string& str, const std::string& chars = "\t\n\v\f\r ")
        {
            str.erase(0, str.find_first_not_of(chars));
            return str;
        }
         
        inline std::string& RightTrim(std::string& str, const std::string& chars = "\t\n\v\f\r ")
        {
            str.erase(str.find_last_not_of(chars) + 1);
            return str;
        }
         
        inline std::string& Trim(std::string& str, const std::string& chars = "\t\n\v\f\r ")
        {
            return LeftTrim(RightTrim(str, chars), chars);
        }

        //----------------------------------------------------------------------------------------------------------------------------------
        inline std::vector<std::string> Split(const std::string& theString, const std::string& theDelimiter, bool stripSpaces = false)
        {
            if (theString.empty())
            {
                return {};
            }
            else if (theDelimiter.empty())
            {
                if (stripSpaces)
                {
                    std::string retValue = theString;  // NOLINT(performance-unnecessary-copy-initialization)
                    return { Trim(retValue) };
                }
                return { theString };
            }

            std::vector<std::string> theStringVector;
            size_t  start = 0, end = 0;

            while (end != std::string::npos)
            {
                end = theString.find(theDelimiter, start);

                // If at end, use length=maxLength.  Else use length=end-start.
                theStringVector.push_back(theString.substr(start, (end == std::string::npos) ? std::string::npos : end - start));
                if (stripSpaces)
                {
                    Trim(theStringVector.back());
                }


                // If at end, use start=maxSize.  Else use start=end+delimiter.
                start = ((end > (std::string::npos - theDelimiter.size())) ? std::string::npos : end + theDelimiter.size());
            }

            return theStringVector;
        }

        //----------------------------------------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<unused_marker_t>
        {
            static unused_marker_t FromString(const char* /*value*/)
            {
                return {};
            }

            static std::string ToString(unused_marker_t /*value*/)
            {
                return "";
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<char>
        {
            static char FromString(const char* value)
            {
                return value ? value[0] : '\0';
            }

            static std::string ToString(char value)
            {
                char ReturnedValue[2];
                ReturnedValue[0] = value;
                ReturnedValue[1] = '\0';
                return { ReturnedValue };
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<uint8_t>
        {
            static uint8_t FromString(const char* value)
            {
                return static_cast<uint8_t>(yaget::conv::AtoN<uint8_t>(value));
            }

            static std::string ToString(uint8_t value)
            {
                return std::to_string(value);
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<unsigned short>
        {
            static unsigned short FromString(const char* value)
            {
                return yaget::conv::AtoN<unsigned short>(value);
            }

            static std::string ToString(unsigned short value)
            {
                return std::to_string(value);
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<int>
        {
            static int FromString(const char* value)
            {
                return yaget::conv::AtoN<int>(value);
            }

            static std::string ToString(int value)
            {
                return std::to_string(value);
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<uint32_t>
        {
            static uint32_t FromString(const char* value)
            {
                return yaget::conv::AtoN<uint32_t>(value);
            }

            static std::string ToString(uint32_t value)
            {
                return std::to_string(value);
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<size_t>
        {
            static size_t FromString(const char* value)
            {
                return yaget::conv::AtoN<size_t>(value);
            }

            static std::string ToString(size_t value)
            {
                return std::to_string(value);
            }
        };

        template <>
        struct Convertor<int64_t>
        {
            static int64_t FromString(const char* value)
            {
                return yaget::conv::AtoN<int64_t>(value);
            }

            static std::string ToString(int64_t value)
            {
                return std::to_string(value);
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<bool>
        {
            static bool FromString(const char* value)
            {
                return yaget::conv::AtoN<bool>(value);
            }

            static std::string ToString(bool value)
            {
                return value ? "True" : "False";
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<float>
        {
            static float FromString(const char* value)
            {
                return value ? yaget::conv::AtoN<float>(value) : 0.0f;
            }

            static std::string ToString(float value)
            {
                return std::format("{:.2f}", value);
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<std::string>
        {
            static std::string FromString(const char* value)
            {
                return { value };
            }

            static std::string ToString(const std::string& value)
            {
                return value;
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<const char*>
        {
            static const char* FromString(const char* value)
            {
                return value;
            }

            static std::string ToString(const char* value)
            {
                return { value ? value : "" };
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<Guid>
        {
            static Guid FromString(const char* value)
            {
                return value ? Guid(value) : NewGuid();
            }

            static std::string ToString(const Guid& value)
            {
                return value.str();
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<std::vector<std::string>>
        {
            static std::vector<std::string> FromString(const char* value)
            {
                if (value)
                {
                    std::string strValue(value);
                    std::erase(strValue, '[');
                    std::erase(strValue, ']');

                    return conv::Split(strValue, ",", true);
                }

                return {};
            }

            static std::string ToString(const std::vector<std::string>& value)
            {
                if (!value.empty())
                {
                    return "[ " + conv::Combine(value, ", ") + " ]";
                }

                return {};
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template<> 
        struct Convertor<math3d::Vector4>
        {
            static math3d::Vector4 FromString(const char* value)
            {
                return conv::FromString<DirectX::XMFLOAT4>(value);
            }
            static std::string ToString(const math3d::Vector4& value)
            {
                return conv::ToString(static_cast<DirectX::XMFLOAT4>(value));
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template<> 
        struct Convertor<math3d::Vector3>
        {
            static math3d::Vector3 FromString(const char* value)
            {
                return conv::FromString<DirectX::XMFLOAT3>(value);
            }
            static std::string ToString(const math3d::Vector3& value)
            {
                return conv::ToString(static_cast<DirectX::XMFLOAT3>(value));
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template<> 
        struct Convertor<math3d::Vector2>
        {
            static math3d::Vector2 FromString(const char* value)
            {
                return conv::FromString<DirectX::XMFLOAT2>(value);
            }
            static std::string ToString(const math3d::Vector2& value)
            {
                return conv::ToString(static_cast<DirectX::XMFLOAT2>(value));
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template<> 
        struct Convertor<math3d::Quaternion>
        {
            static math3d::Quaternion FromString(const char* value)
            {
                return conv::FromString<DirectX::XMFLOAT4>(value);
            }
            static std::string ToString(const math3d::Quaternion& value)
            {
                return conv::ToString(static_cast<DirectX::XMFLOAT4>(value));
            }
        };

        //-------------------------------------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<io::Tag>
        {
            static std::string ToString(const io::Tag& value)
            {
                return value.IsValid() ? value.mSectionName + "@" + value.mName : "NULL";
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template<typename V1, typename V2>
        struct Convertor<std::pair<V1, V2>>
        {
            using ValueT = std::pair<V1, V2>;
            static ValueT FromString(const char* value)
            {
                ValueT v{};
                const std::string text(value);
                const Strings tokens = conv::Split(text, "x", true);
                if (!tokens.empty())
                {
                    v.first = conv::FromString<V1>(tokens[0].c_str());

                    if (tokens.size() > 1)
                    {
                        v.second = conv::FromString<V2>(tokens[1].c_str());
                    }
                }

                return v;
            }
            static std::string ToString(const ValueT& value)
            {
                return conv::ToString(value.first) + "x" + conv::ToString(value.second);
            }
        };

        //----------------------------------------------------------------------------------------------------------------------------------
        template<typename... P>
        struct Convertor<std::tuple<P...>>
        {
            using ValueT = std::tuple<P...>;
            static ValueT FromString(const char* value)
            {
                ValueT v{};

                const std::string text(value);
                const Strings tokens = conv::Split(text, ";", true);

                meta::for_loop<ValueT>([&tokens, &v]<std::size_t T0>()
                {
                    constexpr std::size_t elementIndex = T0;
                    using ElementType = std::tuple_element_t<elementIndex, ValueT>;

                    ElementType paramValue = {};
                    if (elementIndex < tokens.size())
                    {
                        const auto& paramString = tokens[elementIndex];
                        paramValue = conv::FromString<ElementType>(paramString.c_str());
                    }


                    std::get<elementIndex>(v) = paramValue;
                });

                return v;
            }
            static std::string ToString(const ValueT& value)
            {
                Strings stringValues;

                meta::for_loop<ValueT>([&stringValues, &value]<std::size_t T0>()
                {
                    constexpr std::size_t elementIndex = T0;

                    using ElementType = std::tuple_element_t<elementIndex, ValueT>;
                    const auto& elementValue = std::get<elementIndex>(value);

                    auto stringResult = conv::ToString(elementValue);
                    stringValues.push_back(stringResult);
                });

                auto result = conv::Combine(stringValues, ";");
                return result;
            }
        };


        //-------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<DirectX::XMFLOAT2>
        {
            // format: { 1.0f, 1.0f }
            static DirectX::XMFLOAT2 FromString(const char* value)
            {
                std::string strValue(value);
                std::erase(strValue, '{');
                std::erase(strValue, '}');

                DirectX::XMFLOAT2 vertex{};
                auto tokens = Split(strValue, ",", true);
                switch (tokens.size())
                {
                    case 2:
                        vertex.y = conv::FromString<float>(tokens[1].c_str());
                        [[fallthrough]];
                    case 1:
                        vertex.x = conv::FromString<float>(tokens[0].c_str());
                        [[fallthrough]];
                }

                return vertex;
            }

            static std::string ToString(const DirectX::XMFLOAT2& value)
            {
                return std::format("{{ {:.4f}, {:.4f} }}", value.x, value.y);
            }
        };


        //-------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<DirectX::XMFLOAT3>
        {
            // format: { 1.0f, 1.0f, 1.0f }
            static DirectX::XMFLOAT3 FromString(const char* value)
            {
                std::string strValue(value);
                std::erase(strValue, '{');
                std::erase(strValue, '}');

                DirectX::XMFLOAT3 vertex{};
                auto tokens = Split(strValue, ",", true);
                switch (tokens.size())
                {
                    case 3:
                        vertex.z = conv::FromString<float>(tokens[2].c_str());
                        [[fallthrough]];
                    case 2:
                        vertex.y = conv::FromString<float>(tokens[1].c_str());
                        [[fallthrough]];
                    case 1:
                        vertex.x = conv::FromString<float>(tokens[0].c_str());
                        [[fallthrough]];
                }

                return vertex;
            }

            static std::string ToString(const DirectX::XMFLOAT3& value)
            {
                return std::format("{{ {:.4f}, {:.4f}, {:.4f} }}", value.x, value.y, value.z);
            }
        };


        //-------------------------------------------------------------------------------------------------
        template <>
        struct Convertor<DirectX::XMFLOAT4>
        {
            // format: { 1.0f, 1.0f, 1.0f, 1.0f }
            static DirectX::XMFLOAT4 FromString(const char* value)
            {
                std::string strValue(value);
                std::erase(strValue, '{');
                std::erase(strValue, '}');

                DirectX::XMFLOAT4 vertex{};
                auto tokens = Split(strValue, ",", true);
                switch (tokens.size())
                {
                    case 4:
                        vertex.w = conv::FromString<float>(tokens[3].c_str());
                        [[fallthrough]];
                    case 3:
                        vertex.z = conv::FromString<float>(tokens[2].c_str());
                        [[fallthrough]];
                    case 2:
                        vertex.y = conv::FromString<float>(tokens[1].c_str());
                        [[fallthrough]];
                    case 1:
                        vertex.x = conv::FromString<float>(tokens[0].c_str());
                        [[fallthrough]];
                }

                return vertex;
            }

            static std::string ToString(const DirectX::XMFLOAT4& value)
            {
                return std::format("{{ {:.4f}, {:.4f}, {:.4f}, {:.4f} }}", value.x, value.y, value.z, value.w);
            }
        };


        //----------------------------------------------------------------------------------------------------------------------------------
        template<> 
        struct Convertor<math3d::Color>
        {
            static math3d::Color FromString(const char* value)
            {
                return conv::FromString<DirectX::XMFLOAT4>(value);
            }
            static std::string ToString(const math3d::Color& value)
            {
                return conv::ToString<DirectX::XMFLOAT4>(value);
            }
        };

        inline std::string safe(const char* value) { return value ? value : ""; }

        //----------------------------------------------------------------------------------------------------------------------------------
        template<typename T>
        std::string Combine(const T& values, const char* delimiter)
        {
            //using std::to_string;
            std::string result;

            auto it_end = std::end(values);
            const size_t num = values.size();
            for (auto it = std::begin(values); it != it_end; ++it)
            {
                result += conv::Convertor<typename T::value_type>::ToString(*it) + ((delimiter && num > 1 && std::distance(it, it_end) > 1) ? delimiter : "");
            }

            return result;
        }

        template<typename K, typename V>
        std::string Combine(const std::map<K, V>& values, const char* delimiter)
        {
            std::vector<K> indexes;
            for (const auto& [key, value] : values)
            {
                indexes.push_back(key);
            }

            return Combine(indexes, delimiter);
        }

        template<typename K, typename V>
        std::string Combine(const std::unordered_map<K, V>& values, const char* delimiter)
        {
            std::vector<K> indexes;
            for (const auto& [key, value] : values)
            {
                indexes.push_back(key);
            }

            return Combine(indexes, delimiter);
        }

        template<typename T>
        std::string ToString(const T& value)
        {
            if constexpr (std::is_enum_v<T>)
            {
                return std::string{ magic_enum::enum_name(value) };
            }
            else
            {
                return Convertor<T>::ToString(value);
            }
        }

        template<typename T>
        T FromString(const char* value)
        {
            if constexpr (std::is_enum_v<T>)
            {
                auto enumValue = magic_enum::enum_cast<T>(value);
                if (enumValue.has_value())
                {
                    return enumValue.value();
                }

                return T{};
            }
            else
            {
                return Convertor<T>::FromString(value);
            }
        }

        template <typename E>
        std::string EnumBitsToString(E value, std::string prefix = "")
        {
            std::string result;

            auto temp_value = static_cast<uint64_t>(value); // Work with a copy

            if (!prefix.empty())
            {
                prefix += "::";
            }

            if (temp_value == 0)
            {
                result = prefix + std::string(magic_enum::enum_name(value));
            }

            while (temp_value != 0)
            {
                // The expression (temp_value & -temp_value) isolates the least significant set bit
                uint64_t lsb = temp_value & (-static_cast<int64_t>(temp_value));

                auto singleValue = static_cast<E>(lsb);
                const auto enumName = magic_enum::enum_name(singleValue);

                result += result.empty() ? prefix + std::string(enumName) : " | " + prefix + std::string(enumName);

                // Clear the least significant set bit
                temp_value ^= lsb;
                // Alternatively, a common trick to clear the LSB: temp_value &= (temp_value - 1);
            }

            return result;
        }

    } // namespace conv

    //! compare if sourceString can match filterString pattern
    //! c:/folder/bar.txt
    //! *.txt, b*.txt, ba?.txt
    bool WildCompare(const std::string& filterString, const std::string& sourceString);
    inline bool WildCompareI(const std::string& filterString, const std::string& sourceString)
    {
        const auto pattern = conv::ToLower(filterString);
        const auto fullString = conv::ToLower(sourceString);
        return WildCompare(pattern, fullString);
    }

    //! Compare 2 strings case insensitive
    inline bool CompareI(const std::string& elem1, const std::string& elem2)
    {
        return conv::ToLower(elem1) == conv::ToLower(elem2);
    }


    namespace internal
    {
        template<class TupType, size_t... I>
        void print_tuple(const TupType& _tup, std::index_sequence<I...>, std::string& message)
        {
            //(..., (message += (I == 0 ? "" : ", ") + conv::Convertor<std::tuple_element_t<I, TupType>>::ToString(std::get<I>(_tup))));
            (..., (message += (I == 0 ? "" : ", ") + conv::ToString(std::get<I>(_tup))));
        }

    }

    template<class... T>
    std::string print_tuple(const std::tuple<T...>& _tup)
    {
        std::string message;
        internal::print_tuple(_tup, std::make_index_sequence<sizeof...(T)>(), message);
        return message;
    }

    //inline bool WildCompareISafe(const std::string& wild, const std::string& string)
    //{
    //    std::string pattern = NormalizePath(wild, false, false);
    //    std::string fullString = NormalizePath(string, false, false);
    //    return WildCompareI(pattern, fullString);
    //}


    ////! Return string which will have ending path seperator added if one does not exist
    //std::string NormalizePath(const std::string& pathName, bool bAddSeperator = true, bool bCheckAsWild = true);

    ////! Checks if pString null or pString[0] is null
    //bool IsNull(const char *pString);

    ////! Retunr true if text has any of DOS wild chars' ('*', '?') only so far
    //bool IsWildString(const std::string& text);

    ////! Return TRUE if string matches wild pattern which follows DOS style wild card file format
    //bool WildCompare(const char *wild, const char *string);

    //inline bool WildCompare(const std::string& wild, const std::string& string)
    //{
    //    return WildCompare(wild.c_str(), string.c_str());
    //}

    //inline bool WildCompareI(const std::string& wild, const std::string& string)
    //{
    //    std::string pattern = boost::to_lower_copy(wild);
    //    std::string fullString = boost::to_lower_copy(string);
    //    return WildCompare(pattern.c_str(), fullString.c_str());
    //}

    //inline bool WildCompareISafe(const std::string& wild, const std::string& string)
    //{
    //    std::string pattern = NormalizePath(wild, false,  false);
    //    std::string fullString = NormalizePath(string, false,  false);
    //    return WildCompareI(pattern, fullString);
    //}

    ////! Helper function to convert string into number
    ////! string can be in hex form (0x...) or decimal notation
    //template <class T>
    //T from_string(const std::string& s)
    //{
    //    std::istringstream iss(s);
    //    T t(0);
    //    if (boost::istarts_with(s, std::string("0x")))
    //    {
    //        (iss >> std::hex >> t);
    //    }
    //    else
    //    {
    //        (iss >> std::dec >> t);
    //    }
    //    return t;
    //}

    //// ------------------------------------------------------------
    //// inline implementation
    //inline bool IsNull(const char *pString)
    //{
    //    // return true if pString is NULL or pString points to NULL string
    //    return (pString && *pString != 0) == false;
    //}
} // namespace yaget
