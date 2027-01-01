#include <catch2/catch_amalgamated.hpp>
#include "MacroParser.h"

TEST_CASE("MacroParser: Empty string throws", "[MacroParser]") {
    Macro macro;
    bool threw = false;
    try { MacroParser::parse("", macro); } catch (const std::runtime_error&) { threw = true; } catch (...) {}
    CHECK(threw);
}

TEST_CASE("MacroParser: Simple button sequence", "[MacroParser]") {
    Macro macro;
    MacroParser::parse("A, B, X, Y", macro);

    REQUIRE(macro.getSteps().size() == 4);
    CHECK(macro.getSteps()[0].effect.btnA == true);
    CHECK(macro.getSteps()[1].effect.btnB == true);
    CHECK(macro.getSteps()[2].effect.btnX == true);
    CHECK(macro.getSteps()[3].effect.btnY == true);

    REQUIRE(macro.getMode()    == MacroRepeatMode::Once);
    REQUIRE(macro.getTotalMs() == 0);    // totalMs unused in Once mode
    REQUIRE(macro.getCycleMs() == 800);  // 4 items * 200ms default step
}

TEST_CASE("MacroParser: Combo with explicit hold", "[MacroParser]") {
    Macro macro;
    MacroParser::parse("A + B=1000", macro);

    REQUIRE(macro.getSteps().size() == 1);
    CHECK(macro.getSteps()[0].effect.btnA == true);
    CHECK(macro.getSteps()[0].effect.btnB == true);
    CHECK(macro.getSteps()[0].holdMs      == 1000);

    REQUIRE(macro.getMode()    == MacroRepeatMode::Once);
    REQUIRE(macro.getTotalMs() == 0);     // Once mode
    REQUIRE(macro.getCycleMs() == 1000);  // slotMs = holdMs when '=' is used
}

TEST_CASE("MacroParser: Analog axis values", "[MacroParser]") {
    Macro macro;
    MacroParser::parse("LAX0.5, LAY-0.5, RAX1.0, RAY-1.0", macro);

    REQUIRE(macro.getSteps().size() == 4);
    CHECK(macro.getSteps()[0].effect.leftX  == 0.5f);
    CHECK(macro.getSteps()[1].effect.leftY  == -0.5f);
    CHECK(macro.getSteps()[2].effect.rightX == 1.0f);
    CHECK(macro.getSteps()[3].effect.rightY == -1.0f);

    REQUIRE(macro.getMode()    == MacroRepeatMode::Once);
    REQUIRE(macro.getTotalMs() == 0);
    REQUIRE(macro.getCycleMs() == 800);
}

TEST_CASE("MacroParser: Timed repeat group", "[MacroParser]") {
    Macro macro;
    MacroParser::parse("(A, B)*5000", macro);

    REQUIRE(macro.getSteps().size() > 0);
    REQUIRE(macro.getMode()    == MacroRepeatMode::TimedMs);
    REQUIRE(macro.getTotalMs() == 5000);
    REQUIRE(macro.getCycleMs() == 400);  // 2 items * 200ms default step
}

TEST_CASE("MacroParser: Timed repeat group N/M", "[MacroParser]") {
    Macro macro;
    MacroParser::parse("(A, B)*10000/30", macro);

    REQUIRE(macro.getSteps().size() > 0);
    REQUIRE(macro.getMode()    == MacroRepeatMode::TimedMs);
    REQUIRE(macro.getTotalMs() == 10000);
    REQUIRE(macro.getCycleMs() == 333);  // 10000 / 30 integer division
}

TEST_CASE("MacroParser: Repeat until release", "[MacroParser]") {
    Macro macro;
    MacroParser::parse("(A, B)*UP", macro);

    REQUIRE(macro.getSteps().size() > 0);
    REQUIRE(macro.getMode() == MacroRepeatMode::UntilRelease);
}

TEST_CASE("MacroParser: Toggle repeat", "[MacroParser]") {
    Macro macro;
    MacroParser::parse("(A, B)*DO", macro);

    REQUIRE(macro.getSteps().size() > 0);
    REQUIRE(macro.getMode() == MacroRepeatMode::Toggle);
}

TEST_CASE("MacroParser: Bare number is a wait with no steps", "[MacroParser]") {
    Macro macro;
    MacroParser::parse("500", macro);

    // A bare number is pure duration — no button/axis effect, no compiled step
    REQUIRE(macro.getSteps().size() == 0);
    REQUIRE(macro.getMode()    == MacroRepeatMode::Once);
    REQUIRE(macro.getCycleMs() == 500);
}

TEST_CASE("MacroParser: Unknown token throws", "[MacroParser]") {
    Macro macro;
    bool threw = false;
    try { MacroParser::parse("INVALID_TOKEN", macro); } catch (const std::runtime_error&) { threw = true; } catch (...) {}
    CHECK(threw);
}

TEST_CASE("MacroParser: Unknown repeat keyword throws", "[MacroParser]") {
    Macro macro;
    bool threw = false;
    try { MacroParser::parse("(A, B)*INVALID", macro); } catch (const std::runtime_error&) { threw = true; } catch (...) {}
    CHECK(threw);
}

TEST_CASE("MacroParser: Negative hold is rejected", "[MacroParser]") {
    // REQUIRE_THROWS_AS causes SIGSEGV in this specific path under MSVC+Catch2.
    // Manual try-catch is equivalent and stable.
    Macro macro;
    bool threw = false;
    try {
        MacroParser::parse("A=-100", macro);
    } catch (const std::runtime_error&) {
        threw = true;
    } catch (...) {}
    CHECK(threw);
}

TEST_CASE("MacroParser: Zero total time is valid, not a throw", "[MacroParser]") {
    Macro macro;
    // N=0 is valid — parser only requires M>0
    REQUIRE_NOTHROW(MacroParser::parse("(A, B)*0/30", macro));
    REQUIRE(macro.getMode()    == MacroRepeatMode::TimedMs);
    REQUIRE(macro.getTotalMs() == 0);
}

// ─── Repeats inside a sequence: each one belongs to the item it follows, and no text is dropped.

TEST_CASE("MacroParser: steps after a leading repeat are kept", "[MacroParser]") {
    for (const char* dsl : { "A*1000, B", "(A)*1000, B", "((A)*1000, B)" }) {
        CAPTURE(dsl);
        Macro macro;
        MacroParser::parse(dsl, macro);

        const auto& steps = macro.getSteps();
        REQUIRE(steps.size() == 6);          // A every 200 ms for 1000 ms, then B
        for (int i = 0; i < 5; ++i) {
            CHECK(steps[i].effect.btnA);
            CHECK(steps[i].startMs == i * 200);
        }
        CHECK(steps[5].effect.btnB);
        CHECK_FALSE(steps[5].effect.btnA);
        CHECK(steps[5].startMs == 1000);
        CHECK(macro.getMode()    == MacroRepeatMode::Once);
        CHECK(macro.getCycleMs() == 1200);
    }
}

TEST_CASE("MacroParser: a trailing repeat applies only to the last item", "[MacroParser]") {
    Macro macro;
    MacroParser::parse("A, B*1000/10", macro);

    const auto& steps = macro.getSteps();
    REQUIRE(steps.size() == 11);             // A once, B ten times
    CHECK(steps[0].effect.btnA);
    for (int i = 1; i <= 10; ++i) {
        CHECK(steps[i].effect.btnB);
        CHECK_FALSE(steps[i].effect.btnA);
        CHECK(steps[i].startMs == 200 + (i - 1) * 100);
    }
    CHECK(macro.getMode()    == MacroRepeatMode::Once);
    CHECK(macro.getCycleMs() == 1200);
}

TEST_CASE("MacroParser: a single repeated item loops as a whole macro", "[MacroParser]") {
    Macro macro;
    MacroParser::parse("A*5000", macro);
    CHECK(macro.getSteps().size() == 1);
    CHECK(macro.getMode()    == MacroRepeatMode::TimedMs);
    CHECK(macro.getTotalMs() == 5000);
    CHECK(macro.getCycleMs() == 200);

    MacroParser::parse("A*UP", macro);
    CHECK(macro.getMode() == MacroRepeatMode::UntilRelease);

    MacroParser::parse(" ( A + B = 50 ) * DO ", macro);
    CHECK(macro.getMode()    == MacroRepeatMode::Toggle);
    CHECK(macro.getCycleMs() == 50);
}

TEST_CASE("MacroParser: *UP and *DO are rejected on part of a sequence", "[MacroParser]") {
    // Manual try-catch: see "Negative hold is rejected".
    for (const char* dsl : { "A, B*UP", "A*UP, B", "A, (B, X)*DO", "((A)*UP, B)" }) {
        CAPTURE(dsl);
        Macro macro;
        bool threw = false;
        try { MacroParser::parse(dsl, macro); } catch (const std::runtime_error&) { threw = true; } catch (...) {}
        CHECK(threw);
    }
}

TEST_CASE("MacroParser: leftover text is an error, not silently dropped", "[MacroParser]") {
    for (const char* dsl : { "A B", "A)", "(A, B) X", "A*1000 B", "A*1000*2", "   " }) {
        CAPTURE(dsl);
        Macro macro;
        bool threw = false;
        try { MacroParser::parse(dsl, macro); } catch (const std::runtime_error&) { threw = true; } catch (...) {}
        CHECK(threw);
    }
}

// The editor builds its message, in the UI language, from these three values.
TEST_CASE("MacroParser: errors carry a code, a position and the offending text", "[MacroParser]") {
    using Code = MacroParseError::Code;
    struct Case { const char* dsl; Code code; int position; const char* detail; };
    const Case cases[] = {
        { "   ",       Code::Empty,             -1, ""    },
        { "A B",       Code::UnexpectedText,     2, "B"   },
        { "A \xC3\xB1", Code::UnexpectedText,    2, "\xC3\xB1" },   // a whole UTF-8 character, not half
        { "A, B*UP",   Code::PartialLoop,       -1, ""    },
        { "A, *1000",  Code::ExpectedToken,      3, ""    },
        { "A, foo",    Code::UnknownToken,       3, "FOO" },
        { "A*OP",      Code::UnknownRepeatMode, -1, "OP"  },
        { "A*1000/0",  Code::RepeatCountZero,   -1, ""    },
        { "A=",        Code::ExpectedInteger,    2, ""    },
        { "LAX",       Code::ExpectedNumber,     3, ""    },
        { "(A, B",     Code::ExpectedChar,       5, ")"   },
    };
    for (const auto& c : cases) {
        CAPTURE(c.dsl);
        Macro macro;
        bool threw = false;
        try {
            MacroParser::parse(c.dsl, macro);
        } catch (const MacroParseError& e) {
            threw = true;
            CHECK(e.code()     == c.code);
            CHECK(e.position() == c.position);
            CHECK(e.detail()   == c.detail);
        } catch (...) {}
        CHECK(threw);
    }
}
