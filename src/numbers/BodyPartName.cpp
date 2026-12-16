#include "BodyPartName.h"

#include <algorithm>
#include <vector>

#include "numbers/DamageRecord.h"

namespace floating_damage
{
    namespace
    {
        // the body part types that have a side, as BGSBodyPartData::PartType numbers them
        constexpr int LEFT_ARM_1 = 6;
        constexpr int LEFT_ARM_2 = 7;
        constexpr int RIGHT_ARM_1 = 8;
        constexpr int RIGHT_ARM_2 = 9;
        constexpr int LEFT_LEG_1 = 10;
        constexpr int LEFT_LEG_3 = 12;
        constexpr int RIGHT_LEG_1 = 13;
        constexpr int RIGHT_LEG_3 = 15;
        constexpr int LEFT_FOOT = 23;
        constexpr int RIGHT_FOOT = 24;

        /**
         * The byte length of the UTF-8 sequence starting at a position: 1 for ASCII and for a byte that starts no valid
         * sequence, so text in another encoding passes through byte by byte.
         */
        std::size_t sequenceLength(const std::string_view text, const std::size_t at)
        {
            const auto lead = static_cast<unsigned char>(text[at]);
            std::size_t length = 1;
            if ((lead & 0xE0) == 0xC0) {
                length = 2;
            } else if ((lead & 0xF0) == 0xE0) {
                length = 3;
            } else if ((lead & 0xF8) == 0xF0) {
                length = 4;
            }
            if (length == 1 || at + length > text.size()) {
                return 1;
            }
            for (std::size_t i = 1; i < length; ++i) {
                if ((static_cast<unsigned char>(text[at + i]) & 0xC0) != 0x80) {
                    return 1;
                }
            }
            return length;
        }

        /**
         * A code point from its UTF-8 sequence, as sequenceLength cut it.
         */
        char32_t decode(const std::string_view sequence)
        {
            const auto lead = static_cast<unsigned char>(sequence[0]);
            if (sequence.size() == 1) {
                return lead;
            }
            auto codepoint = static_cast<char32_t>(lead & (0x7F >> sequence.size()));
            for (std::size_t i = 1; i < sequence.size(); ++i) {
                codepoint = (codepoint << 6) | (static_cast<unsigned char>(sequence[i]) & 0x3F);
            }
            return codepoint;
        }

        /**
         * Appends a code point to text as its UTF-8 sequence of 1 to 4 bytes.
         */
        void encode(const char32_t codepoint, std::string& out)
        {
            if (codepoint < 0x80) {
                out += static_cast<char>(codepoint);
            } else if (codepoint < 0x800) {
                out += static_cast<char>(0xC0 | (codepoint >> 6));
                out += static_cast<char>(0x80 | (codepoint & 0x3F));
            } else if (codepoint < 0x10000) {
                out += static_cast<char>(0xE0 | (codepoint >> 12));
                out += static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
                out += static_cast<char>(0x80 | (codepoint & 0x3F));
            } else {
                out += static_cast<char>(0xF0 | (codepoint >> 18));
                out += static_cast<char>(0x80 | ((codepoint >> 12) & 0x3F));
                out += static_cast<char>(0x80 | ((codepoint >> 6) & 0x3F));
                out += static_cast<char>(0x80 | (codepoint & 0x3F));
            }
        }

        /**
         * A letter's capital in the scripts of the game's Western languages: Basic Latin, Latin-1, Latin Extended-A (Polish,
         * Czech) and Cyrillic. Any other code point is its own capital, as CJK has no case.
         */
        char32_t capital(const char32_t c)
        {
            if (c >= U'a' && c <= U'z') {
                return c - 0x20;
            }
            if (c >= 0xE0 && c <= 0xFE) {
                return c == 0xF7 ? c : c - 0x20; // 0xF7 is the division sign
            }
            if (c == 0xFF) {
                return 0x178;
            }
            if (c == 0x131) {
                return U'I'; // dotless i
            }
            // Latin Extended-A pairs a capital with its small letter: capital even in these two runs, odd in the other two
            if ((c >= 0x100 && c <= 0x137) || (c >= 0x14A && c <= 0x177)) {
                return (c & 1) != 0 ? c - 1 : c;
            }
            if ((c >= 0x139 && c <= 0x148) || (c >= 0x179 && c <= 0x17E)) {
                return (c & 1) == 0 ? c - 1 : c;
            }
            if (c >= 0x430 && c <= 0x44F) {
                return c - 0x20;
            }
            if (c >= 0x450 && c <= 0x45F) {
                return c - 0x50;
            }
            return c;
        }

        /**
         * Text's words: the runs between spaces, empty ones (two spaces in a row) left out.
         */
        std::vector<std::string_view> words(const std::string_view text)
        {
            std::vector<std::string_view> out;
            std::size_t start = 0;
            while (start < text.size()) {
                const auto end = (std::min)(text.find(' ', start), text.size());
                if (end > start) {
                    out.push_back(text.substr(start, end - start));
                }
                start = end + 1;
            }
            return out;
        }

        /**
         * Text's characters, each its UTF-8 sequence as sequenceLength cuts it.
         */
        std::vector<std::string_view> characters(const std::string_view text)
        {
            std::vector<std::string_view> out;
            for (std::size_t at = 0; at < text.size();) {
                const auto length = sequenceLength(text, at);
                out.push_back(text.substr(at, length));
                at += length;
            }
            return out;
        }

        /**
         * Whether text holds a character of three UTF-8 bytes or more, as the scripts written without spaces between words
         * (Chinese, Japanese) are.
         */
        bool hasWideCharacters(const std::string_view text)
        {
            return std::ranges::any_of(text, [](const char c) {
                return static_cast<unsigned char>(c) >= 0xE0;
            });
        }
    }

    /**
     * The body part type on the other side of the body from one (BGSBodyPartData::PartType): the left arm's two parts with
     * the right arm's, the legs' three with theirs, the feet; NO_LIMB for a part with no side (the head, the torso).
     */
    int sidePartner(const int limb)
    {
        if (limb >= LEFT_ARM_1 && limb <= LEFT_ARM_2) {
            return limb + (RIGHT_ARM_1 - LEFT_ARM_1);
        }
        if (limb >= RIGHT_ARM_1 && limb <= RIGHT_ARM_2) {
            return limb - (RIGHT_ARM_1 - LEFT_ARM_1);
        }
        if (limb >= LEFT_LEG_1 && limb <= LEFT_LEG_3) {
            return limb + (RIGHT_LEG_1 - LEFT_LEG_1);
        }
        if (limb >= RIGHT_LEG_1 && limb <= RIGHT_LEG_3) {
            return limb - (RIGHT_LEG_1 - LEFT_LEG_1);
        }
        if (limb == LEFT_FOOT) {
            return RIGHT_FOOT;
        }
        return limb == RIGHT_FOOT ? LEFT_FOOT : NO_LIMB;
    }

    /**
     * The leg a foot part type belongs to (LeftFoot -> LeftLeg1, RightFoot -> RightLeg1), NO_LIMB for any other part. VATS
     * has no foot target, and a race's foot entries carry internal names ("RaiderLeftFoot"), so a foot Hit is named as its
     * leg.
     */
    int footLeg(const int limb)
    {
        if (limb == LEFT_FOOT) {
            return LEFT_LEG_1;
        }
        return limb == RIGHT_FOOT ? RIGHT_LEG_1 : NO_LIMB;
    }

    /**
     * A part's name without its side, in any language: what it shares with its partner's name is kept, the words that
     * differ (the side) dropped ("LEFT ARM" / "RIGHT ARM" -> "ARM", "BRAS GAUCHE" -> "BRAS", "FRONT LEFT LEG" -> "FRONT
     * LEG"), word by word, or character by character in CJK with no spaces (左腕 -> 腕). Kept whole when the two share
     * nothing, nothing differs, or it is one word in a spaced script. Upper-case both names first.
     */
    std::string sidelessName(const std::string_view name, const std::string_view partnerName)
    {
        if (partnerName.empty() || name == partnerName) {
            return std::string(name);
        }
        std::vector<std::string_view> own;
        std::vector<std::string_view> partner;
        std::string_view separator;
        if (name.contains(' ') || partnerName.contains(' ')) {
            own = words(name);
            partner = words(partnerName);
            separator = " ";
        } else if (hasWideCharacters(name) && hasWideCharacters(partnerName)) {
            own = characters(name);
            partner = characters(partnerName);
        } else {
            return std::string(name);
        }

        const auto shortest = (std::min)(own.size(), partner.size());
        std::size_t leading = 0;
        while (leading < shortest && own[leading] == partner[leading]) {
            ++leading;
        }
        std::size_t trailing = 0;
        while (trailing < shortest - leading && own[own.size() - 1 - trailing] == partner[partner.size() - 1 - trailing]) {
            ++trailing;
        }
        if (leading + trailing == 0 || leading + trailing == own.size()) {
            return std::string(name);
        }

        std::string out;
        const auto append = [&](const std::string_view part) {
            if (!out.empty()) {
                out += separator;
            }
            out += part;
        };
        for (std::size_t i = 0; i < leading; ++i) {
            append(own[i]);
        }
        for (std::size_t i = own.size() - trailing; i < own.size(); ++i) {
            append(own[i]);
        }
        return out;
    }

    /**
     * UTF-8 text in capitals, for the letters capital() knows; bytes that are no valid UTF-8 pass through unchanged.
     */
    std::string upperCase(const std::string_view text)
    {
        std::string out;
        out.reserve(text.size());
        for (std::size_t at = 0; at < text.size();) {
            const auto length = sequenceLength(text, at);
            const auto sequence = text.substr(at, length);
            const auto codepoint = decode(sequence);
            if (length == 1 && codepoint >= 0x80) {
                out += sequence;
            } else {
                encode(capital(codepoint), out);
            }
            at += length;
        }
        return out;
    }
}
