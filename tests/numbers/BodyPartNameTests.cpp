#include <catch2/catch_test_macros.hpp>

#include "numbers/BodyPartName.h"

// A body part Tag's text from the game's part names: src/numbers/BodyPartName.cpp. The English names are the game's
// (read through devbench `bodyparts`); the other languages' are representative of how each writes a side, not read from
// their string files, which this install does not have.

using namespace floating_damage;

namespace
{
    // the Tag the game code makes: both names upper-cased, then the side dropped
    std::string tag(const std::string_view name, const std::string_view partner)
    {
        return sidelessName(upperCase(name), upperCase(partner));
    }
}

TEST_CASE("BodyPartName: English drops the side word, wherever it stands")
{
    CHECK(tag("Left Arm", "Right Arm") == "ARM");
    CHECK(tag("Right Leg", "Left Leg") == "LEG");
    CHECK(tag("Left Legs", "Right Legs") == "LEGS"); // a Mole Rat's
    CHECK(tag("Front Left Leg", "Front Right Leg") == "FRONT LEG");
    CHECK(tag("Left Arm Upper", "Right Arm Upper") == "ARM UPPER");
}

TEST_CASE("BodyPartName: the Western languages drop the side before or after the part")
{
    CHECK(tag("Bras gauche", "Bras droit") == "BRAS"); // French
    CHECK(tag("Linker Arm", "Rechter Arm") == "ARM"); // German
    CHECK(tag("Linkes Bein", "Rechtes Bein") == "BEIN"); // German: the side's ending differs, the word goes whole
    CHECK(tag("Braccio sinistro", "Braccio destro") == "BRACCIO"); // Italian
    CHECK(tag("Brazo izquierdo", "Brazo derecho") == "BRAZO"); // Spanish
    CHECK(tag("Braço esquerdo", "Braço direito") == "BRAÇO"); // Brazilian Portuguese
    CHECK(tag("Lewa ręka", "Prawa ręka") == "RĘKA"); // Polish
    CHECK(tag("Lewa noga", "Prawa noga") == "NOGA"); // Polish: the side's ending matches, the word goes whole
    CHECK(tag("Левая рука", "Правая рука") == "РУКА"); // Russian
}

TEST_CASE("BodyPartName: Chinese and Japanese drop the side character")
{
    CHECK(tag("左腕", "右腕") == "腕"); // Japanese
    CHECK(tag("左前脚", "右前脚") == "前脚"); // Japanese, a two-character part
    CHECK(tag("左臂", "右臂") == "臂"); // Chinese
    CHECK(tag("왼쪽 팔", "오른쪽 팔") == "팔"); // Korean writes spaces
}

TEST_CASE("BodyPartName: a name is kept whole when there is no side to tell")
{
    // no partner: the head, the torso, a race with one side named
    CHECK(tag("Head", "") == "HEAD");
    // the same name on both sides
    CHECK(tag("Leg", "Leg") == "LEG");
    // nothing shared, so nothing tells the side from the part
    CHECK(tag("Left Pincer", "Right Claw") == "LEFT PINCER");
    // one word in a spaced script
    CHECK(tag("Leftarm", "Rightarm") == "LEFTARM");
    // the partner's name is the whole of this one
    CHECK(tag("Arm", "Right Arm") == "ARM");
}

TEST_CASE("BodyPartName: upper case covers Latin, its accents and Cyrillic, and leaves the rest")
{
    CHECK(upperCase("Optical sensor") == "OPTICAL SENSOR");
    CHECK(upperCase("éèàçôü ñ ß") == "ÉÈÀÇÔÜ Ñ ß");
    CHECK(upperCase("ąćęłńóśźż") == "ĄĆĘŁŃÓŚŹŻ");
    CHECK(upperCase("ёжщ") == "ЁЖЩ");
    CHECK(upperCase("腕 2") == "腕 2");
    // bytes that are no valid UTF-8 pass through
    CHECK(upperCase("a\xE9z") == "A\xE9Z");
}
