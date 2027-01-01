#pragma once
#include <stdexcept>
#include <string>
#include "Macro.h"

// Syntax error found by MacroParser. what() is the English text for the log; the UI builds its own
// text from code(), position() and detail(), so the parser needs to know nothing about languages.
class MacroParseError : public std::runtime_error {
public:
    enum class Code {
        Empty, UnexpectedText, PartialLoop, ExpectedToken, UnknownToken,
        UnknownRepeatMode, RepeatCountZero, ExpectedInteger, ExpectedNumber, ExpectedChar,
        Count   // number of codes, keep last
    };

    MacroParseError(Code code, const std::string& message, int position = -1, const std::string& detail = {})
        : std::runtime_error(message), m_code(code), m_position(position), m_detail(detail) {}

    Code               code()     const { return m_code; }
    int                position() const { return m_position; }  // 0-based, -1 if it does not apply
    const std::string& detail()   const { return m_detail; }    // offending or missing text, may be empty

    // Stable name of a code, e.g. "unknown_token". The UI string key is "macros.parse_" + this name.
    static const char* codeName(Code code);

private:
    Code        m_code;
    int         m_position;
    std::string m_detail;
};

// Parses a compact macro execution string into a compiled Macro.
//
// Syntax summary:
//   Buttons  : A B X Y  L1 R1 L2 R2 L3 R3  CU CD CL CR CUR CUL CDR CDL  ST SE HO
//   Analog   : LAX<v>  LAY<v>  RAX<v>  RAY<v>   (value in [-1.0 .. 1.0])
//   Combo    : token + token + ...            (simultaneous)
//   Sequence : item , item , ...             (sequential, DEFAULT_STEP_MS apart)
//   Hold     : B=1000                        (hold B for 1000 ms)
//   Wait     : 500                           (bare number = pause 500 ms)
//   Repeat   : expr*N                        (loop for N ms, default interval)
//              expr*N/M                      (loop N ms, M times)
//              expr*UP                       (loop while trigger is held)
//              expr*DO                       (toggle loop on/off)
//   Group    : ( sequence )*repeat_spec      (repeat the whole sequence)
//   A repeat applies only to the item it follows: "A, B*1000" presses A, then repeats B.
//   *UP / *DO can only repeat the whole macro.
//
// Examples:
//   "CU, CUR, CR + X"
//   "A + Y"
//   "B=1000"
//   "(A, B, C)*5000"
//   "(RAX0 + RAY1, 30, RAX1 + RAY0, 30, RAX0 + RAY-1, 30, RAX-1 + RAY0, 30)*10000"
//
class MacroParser {
public:
    // Parses 'execution' and configures 'macro'.
    // Throws MacroParseError on any syntax error.
    static void parse(const std::string& execution, Macro& macro);

private:
    // Default timings (all in milliseconds)
    static constexpr int DEFAULT_STEP_MS  = 200;  // slot per comma-separated item
    static constexpr int DEFAULT_PRESS_MS =  80;  // button hold duration within a slot

    // --- Internal state ---
    std::string m_src;
    int         m_pos = 0;

    explicit MacroParser(const std::string& src) : m_src(src), m_pos(0) {}

    // --- Sub-results ---
    struct ParsedSeq  { std::vector<CompiledStep> steps; int durationMs = 0; };
    struct RepeatSpec { MacroRepeatMode mode = MacroRepeatMode::Once; int totalMs = 0; int cycleMs = 0; };

    // --- Top-level ---
    void doParse(Macro& macro);

    // --- Grammar levels ---
    ParsedSeq   parseSequence();
    ParsedSeq   parseItem();          // atom plus its own repeat, unrolled
    ParsedSeq   parseAtom();          // returns 0-based steps + duration
    MacroEffect parseCombo();
    void        parseToken(MacroEffect& effect);
    RepeatSpec  parseRepeatSpec(int innerCycleMs);

    // --- Unrolls a timed repeat into a flat step list ---
    ParsedSeq unroll(const ParsedSeq& inner, const RepeatSpec& rs);

    // --- Number parsers ---
    int   parseInt();
    float parseFloat();

    // --- Utilities ---
    void skipWS();
    bool atEnd() const;
    char peek() const;
    std::string wholeCharAtPos() const;  // like peek(), but never cuts a multi-byte UTF-8 character
    char consume();
    void expectChar(char c);
};
