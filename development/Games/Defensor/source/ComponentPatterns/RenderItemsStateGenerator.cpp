#include "ComponentPatterns/RenderItemsStateGenerator.h"
#include "StringHelpers.h"
#include "DefensorRenderTypes.h"
#include <bit>
#include <bitset>

#include "App/FileUtilities.h"


namespace
{
    inline std::string GetIndent(size_t indent = 0)
    {
        size_t width = 4;
        return std::string(indent * width, ' ');
    }

    template <size_t S>
    void WriteStructComment(yaget::Strings& strings, defensor::render::items::ValidFields fields, size_t indent = 0)
    {
        auto ci = GetIndent(indent);

        std::bitset<S> bits(static_cast<int>(fields));
        auto bitsText = bits.to_string();

        strings.emplace_back(std::format("{}//------------------------------------------------------------------------------------------------", ci));
        strings.emplace_back(std::format("{}// {}", ci, bitsText));
    }

    void WriteStructStart(yaget::Strings& strings, defensor::render::items::ValidFields fields, size_t indent = 0)
    {
        using namespace yaget;
        using namespace defensor::render::items;

        auto ci = GetIndent(indent);
        auto fieldBits = conv::EnumBitsToString<ValidFields>(fields, "ValidFields");

        strings.emplace_back(std::format("{}template <>", ci));
        strings.emplace_back(std::format("{}struct State<{}>", ci, fieldBits));
        strings.emplace_back(std::format("{}{{", ci));
        ci = GetIndent(indent+1);
        strings.emplace_back(std::format("{}constexpr static auto StateFields{{ {} }};", ci, fieldBits));
        strings.emplace_back("");
    }

    void WriteUserStructStart(yaget::Strings& strings, defensor::render::items::ValidFields fields, size_t indent = 0)
    {
        using namespace yaget;
        using namespace defensor::render::items;

        auto ci = GetIndent(indent);
        auto fieldBits = conv::EnumBitsToString<ValidFields>(fields, "ValidFields");

        strings.emplace_back(std::format("{}template <size_t Size, size_t U>", ci));
        strings.emplace_back(std::format("{}struct State<{} | ValidFields::User, Size, U>", ci, fieldBits));
        strings.emplace_back(std::format("{}{{", ci));
        ci = GetIndent(indent+1);
        strings.emplace_back(std::format("{}constexpr static size_t DataSize{{ Size }};", ci, fieldBits));
        strings.emplace_back(std::format("{}constexpr static size_t ViewSize{{ U }};", ci, fieldBits));
        strings.emplace_back(std::format("{}constexpr static auto StateFields{{ {} }};", ci, fieldBits));
        strings.emplace_back("");
}

    void WriteNoneField(yaget::Strings& strings, size_t indent = 1)
    {
        auto ci = GetIndent(indent);

        strings.emplace_back(std::format("{}ValidFields mFields{{ StateFields }};", ci));
        strings.emplace_back(std::format("{}AssetType mAssetType = AssetType::Default;", ci));
        strings.emplace_back(std::format("{}comp::Id_t mId = comp::INVALID_ID;", ci));
    }

    void WriteMatrixField(yaget::Strings& strings, size_t indent = 1)
    {
        auto ci = GetIndent(indent);

        strings.emplace_back("");
        strings.emplace_back(std::format("{}float mMatrix[16]{{}};", ci));
        strings.emplace_back("");
        strings.emplace_back(std::format("{}float* Matrix() {{ return mMatrix; }}", ci));
        strings.emplace_back(std::format("{}const float* Matrix() const {{ return mMatrix; }}", ci));
    }

    void WriteGuidField(yaget::Strings& strings, size_t indent = 1)
    {
        auto ci = GetIndent(indent);

        strings.emplace_back("");
        strings.emplace_back(std::format("{}unsigned char mAssetGuid[16]{{}};", ci));
        strings.emplace_back("");
        strings.emplace_back(std::format("{}Guid AssetGuid() const {{ return Guid{{mAssetGuid}}; }}", ci));
    }

    void WriteNameField(yaget::Strings& strings, size_t indent = 1)
    {
        auto ci = GetIndent(indent);

        strings.emplace_back("");
        strings.emplace_back(std::format("{}char mName[32]{{}};", ci));
        strings.emplace_back("");
        strings.emplace_back(std::format("{}void SetName(const std::string& fromName)", ci));
        strings.emplace_back(std::format("{}{{", ci));

        auto ci2 = GetIndent(indent+1);

        strings.emplace_back(std::format("{}[[maybe_unused]] auto result = strncpy_s(mName, sizeof(mName), fromName.c_str(), _TRUNCATE);", ci2));
        strings.emplace_back(std::format("{}YLOG_CERROR(\"COMP\", result == 0, std::format(\"Failed to copy name: '{{}}' into EntityState. Error code is: '{{}}'\", fromName, result).c_str());", ci2));

        strings.emplace_back(std::format("{}}}", ci));
    }

    void WriteUserField(yaget::Strings& strings, size_t indent = 1)
    {
        auto ci = GetIndent(indent);

        strings.emplace_back("");
        strings.emplace_back(std::format("{}uint8_t mUserData[Size]{{}};", ci));
        strings.emplace_back("");
        strings.emplace_back(std::format("{}io::BufferView UserData() {{ return io::BufferView{{ mUserData, U }}; }}", ci));
    }

    void WriteStructEnd(yaget::Strings& strings, size_t indent = 0)
    {
        auto ci = GetIndent(indent);

        strings.emplace_back(std::format("{}}};", ci));
    }

}

void yaget::render::items_state::generator::GenerateFile(size_t maxBits, const char* filePathName)
{
    using namespace defensor::render::items;

    unsigned max = (1u << std::bit_width(maxBits)) - 1;

    auto numMaxBits = std::bit_width(max);

    constexpr size_t FourBits = 4;
    Strings sourceText;
    for (auto i = 0u; i <= max; ++i)
    {
        if (numMaxBits == FourBits)
        {
            size_t indent = 1;

            using PatternBits = std::bitset<FourBits>;

            auto validFields = static_cast<ValidFields>(i);
            auto fieldsString = conv::EnumBitsToString<ValidFields>(validFields, "ValidFields");
            PatternBits patternBits(i);

            WriteStructComment<FourBits>(sourceText, validFields, indent);

            if ((validFields & ValidFields::User) == ValidFields::User)
            {
                WriteUserStructStart(sourceText, validFields, indent);
            }
            else
            {
                WriteStructStart(sourceText, validFields, indent);
            }

            indent++;
            WriteNoneField(sourceText, indent);

            if ((validFields & ValidFields::Matrix) == ValidFields::Matrix)
            {
                WriteMatrixField(sourceText, indent);
            }
            if ((validFields & ValidFields::AssetGuid) == ValidFields::AssetGuid)
            {
                WriteGuidField(sourceText, indent);
            }
            if ((validFields & ValidFields::Name) == ValidFields::Name)
            {
                WriteNameField(sourceText, indent);
            }
            if ((validFields & ValidFields::User) == ValidFields::User)
            {
                WriteUserField(sourceText, indent);
            }
            indent--;

            WriteStructEnd(sourceText, indent);
            sourceText.emplace_back("");
        }
    }

    std::string sourceCode = conv::Combine(sourceText, "\n");

    std::filesystem::path p(filePathName);
    auto [result, errorMsg] = io::file::AssureDirectories(p.generic_string());
    if (result)
    {
        std::ofstream patternFile(p.generic_string());
        patternFile << sourceCode;
    }
    else
    {
        YLOG_ERROR("DEF", "%s", errorMsg.c_str());
    }

    int z = 0;
    z;
}
