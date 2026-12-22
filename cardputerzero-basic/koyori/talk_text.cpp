#include "talk_text.h"

#include <cstdint>
#include <cstring>

namespace talkjam {
namespace {

struct RomEntry {
  const char* rom;
  const char* kana;
  char vowel;
};

static const RomEntry kRomaji[] = {
  // 4 letters: small kana
  {"XTSU", "ッ", 0}, {"LTSU", "ッ", 0},
  {"XYA", "ャ", 0}, {"XYU", "ュ", 0}, {"XYO", "ョ", 0},
  {"LYA", "ャ", 0}, {"LYU", "ュ", 0}, {"LYO", "ョ", 0},
  // 3 letters: yoon and special syllables
  {"KYA", "キャ", 'a'}, {"KYU", "キュ", 'u'}, {"KYO", "キョ", 'o'},
  {"GYA", "ギャ", 'a'}, {"GYU", "ギュ", 'u'}, {"GYO", "ギョ", 'o'},
  {"SHA", "シャ", 'a'}, {"SHU", "シュ", 'u'}, {"SHO", "ショ", 'o'},
  {"SYA", "シャ", 'a'}, {"SYU", "シュ", 'u'}, {"SYO", "ショ", 'o'},
  {"CYA", "チャ", 'a'}, {"CYU", "チュ", 'u'}, {"CYO", "チョ", 'o'},
  {"CHA", "チャ", 'a'}, {"CHU", "チュ", 'u'}, {"CHO", "チョ", 'o'},
  {"TYA", "チャ", 'a'}, {"TYU", "チュ", 'u'}, {"TYO", "チョ", 'o'},
  {"NYA", "ニャ", 'a'}, {"NYU", "ニュ", 'u'}, {"NYO", "ニョ", 'o'},
  {"HYA", "ヒャ", 'a'}, {"HYU", "ヒュ", 'u'}, {"HYO", "ヒョ", 'o'},
  {"FYU", "フュ", 'u'},
  {"BYA", "ビャ", 'a'}, {"BYU", "ビュ", 'u'}, {"BYO", "ビョ", 'o'},
  {"PYA", "ピャ", 'a'}, {"PYU", "ピュ", 'u'}, {"PYO", "ピョ", 'o'},
  {"MYA", "ミャ", 'a'}, {"MYU", "ミュ", 'u'}, {"MYO", "ミョ", 'o'},
  {"RYA", "リャ", 'a'}, {"RYU", "リュ", 'u'}, {"RYO", "リョ", 'o'},
  {"JYA", "ジャ", 'a'}, {"JYU", "ジュ", 'u'}, {"JYO", "ジョ", 'o'},
  {"DYA", "ヂャ", 'a'}, {"DYU", "ヂュ", 'u'}, {"DYO", "ヂョ", 'o'},
  {"SHI", "シ", 'i'}, {"CHI", "チ", 'i'}, {"TSU", "ツ", 'u'},
  // 2 letters
  {"KA", "カ", 'a'}, {"KI", "キ", 'i'}, {"KU", "ク", 'u'}, {"KE", "ケ", 'e'}, {"KO", "コ", 'o'},
  {"SA", "サ", 'a'}, {"SI", "シ", 'i'}, {"SU", "ス", 'u'}, {"SE", "セ", 'e'}, {"SO", "ソ", 'o'},
  {"TA", "タ", 'a'}, {"TI", "チ", 'i'}, {"TU", "ツ", 'u'}, {"TE", "テ", 'e'}, {"TO", "ト", 'o'},
  {"NA", "ナ", 'a'}, {"NI", "ニ", 'i'}, {"NU", "ヌ", 'u'}, {"NE", "ネ", 'e'}, {"NO", "ノ", 'o'},
  {"HA", "ハ", 'a'}, {"HI", "ヒ", 'i'}, {"HU", "フ", 'u'}, {"HE", "ヘ", 'e'}, {"HO", "ホ", 'o'},
  {"MA", "マ", 'a'}, {"MI", "ミ", 'i'}, {"MU", "ム", 'u'}, {"ME", "メ", 'e'}, {"MO", "モ", 'o'},
  {"YA", "ヤ", 'a'}, {"YU", "ユ", 'u'}, {"YO", "ヨ", 'o'},
  {"RA", "ラ", 'a'}, {"RI", "リ", 'i'}, {"RU", "ル", 'u'}, {"RE", "レ", 'e'}, {"RO", "ロ", 'o'},
  {"WA", "ワ", 'a'}, {"WI", "ウィ", 'i'}, {"WE", "ウェ", 'e'}, {"WO", "ヲ", 'o'},
  {"GA", "ガ", 'a'}, {"GI", "ギ", 'i'}, {"GU", "グ", 'u'}, {"GE", "ゲ", 'e'}, {"GO", "ゴ", 'o'},
  {"ZA", "ザ", 'a'}, {"ZI", "ジ", 'i'}, {"ZU", "ズ", 'u'}, {"ZE", "ゼ", 'e'}, {"ZO", "ゾ", 'o'},
  {"JA", "ジャ", 'a'}, {"JU", "ジュ", 'u'}, {"JO", "ジョ", 'o'},
  {"JI", "ジ", 'i'},
  {"DA", "ダ", 'a'}, {"DI", "ヂ", 'i'}, {"DU", "ヅ", 'u'}, {"DE", "デ", 'e'}, {"DO", "ド", 'o'},
  {"BA", "バ", 'a'}, {"BI", "ビ", 'i'}, {"BU", "ブ", 'u'}, {"BE", "ベ", 'e'}, {"BO", "ボ", 'o'},
  {"PA", "パ", 'a'}, {"PI", "ピ", 'i'}, {"PU", "プ", 'u'}, {"PE", "ペ", 'e'}, {"PO", "ポ", 'o'},
  {"FA", "ファ", 'a'}, {"FI", "フィ", 'i'}, {"FE", "フェ", 'e'}, {"FO", "フォ", 'o'},
  {"VA", "ヴァ", 'a'}, {"VI", "ヴィ", 'i'}, {"VU", "ヴ", 'u'}, {"VE", "ヴェ", 'e'}, {"VO", "ヴォ", 'o'},
  // 1 letter
  {"A", "ア", 'a'}, {"I", "イ", 'i'}, {"U", "ウ", 'u'}, {"E", "エ", 'e'}, {"O", "オ", 'o'},
};

static char up(char c) {
  return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
}

static bool is_vowel(char c) {
  return c == 'A' || c == 'I' || c == 'U' || c == 'E' || c == 'O';
}

static bool is_alpha(char c) {
  return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static bool is_word_char(char c) {
  return is_alpha(c) || c == '\'' || c == '-';
}

static const RomEntry* lookup(const char* s, size_t avail, size_t* len) {
  for (const RomEntry& e : kRomaji) {
    size_t l = strlen(e.rom);
    if (l > avail) continue;
    bool ok = true;
    for (size_t k = 0; k < l; k++) {
      if (up(s[k]) != e.rom[k]) {
        ok = false;
        break;
      }
    }
    if (ok) {
      *len = l;
      return &e;
    }
  }
  return nullptr;
}

static void push_utf8(std::string& out, uint32_t cp) {
  if (cp < 0x80) {
    out += (char)cp;
  } else if (cp < 0x800) {
    out += (char)(0xC0 | (cp >> 6));
    out += (char)(0x80 | (cp & 0x3F));
  } else {
    out += (char)(0xE0 | (cp >> 12));
    out += (char)(0x80 | ((cp >> 6) & 0x3F));
    out += (char)(0x80 | (cp & 0x3F));
  }
}

static bool romaji_to_kana(const std::string& word, std::string& kana) {
  kana.clear();
  char lastVowel = 0;
  for (size_t i = 0; i < word.size();) {
    char c = up(word[i]);

    if (c == '\'') return false;

    if (c == '-') {
      if (!lastVowel) return false;
      kana += "ー";
      lastVowel = 0;
      i++;
      continue;
    }

    if (c == 'N' || c == 'M') {
      char n1 = (i + 1 < word.size()) ? up(word[i + 1]) : 0;
      if (c == 'N' && n1 == '\'') {
        kana += "ン";
        lastVowel = 0;
        i += 2;
        continue;
      }
      if (!is_vowel(n1) && n1 != 'Y') {
        kana += "ン";
        lastVowel = 0;
        i++;
        continue;
      }
    }

    if (!is_vowel(c) && c != 'N' && c != 'M' && i + 1 < word.size() &&
        up(word[i + 1]) == c) {
      kana += "ッ";
      lastVowel = 0;
      i++;
      continue;
    }

    if (c == 'T' && i + 2 < word.size() && up(word[i + 1]) == 'C' &&
        up(word[i + 2]) == 'H') {
      kana += "ッ";
      lastVowel = 0;
      i++;
      continue;
    }

    size_t len = 0;
    const RomEntry* e = lookup(word.c_str() + i, word.size() - i, &len);
    if (!e) return false;

    if (len == 1 && e->vowel && lastVowel == 'o' &&
        (e->vowel == 'u' || e->vowel == 'o')) {
      kana += "ー";
    } else {
      kana += e->kana;
      lastVowel = e->vowel;
    }
    i += len;
  }
  return !kana.empty();
}

static bool append_checked(std::string& out, const char* s, size_t n) {
  if ((int)(out.size() + n) > kMaxTextBytes) return false;
  out.append(s, n);
  return true;
}

static bool append_checked(std::string& out, const std::string& s) {
  return append_checked(out, s.data(), s.size());
}

} // namespace

bool convert(const std::string& raw, std::string& out, std::string& err) {
  out.clear();
  err.clear();
  if (raw.empty()) {
    err = "empty text";
    return false;
  }
  if (raw.size() > (size_t)kMaxTextBytes) {
    err = "text exceeds 1024 bytes";
    return false;
  }

  for (size_t i = 0; i < raw.size();) {
    unsigned char c = (unsigned char)raw[i];

    if (c >= 0xA1 && c <= 0xDF) {
      std::string one;
      push_utf8(one, 0xFF61u + (uint32_t)(c - 0xA1));
      if (!append_checked(out, one)) {
        err = "text exceeds 1024 bytes";
        return false;
      }
      i++;
      continue;
    }

    if (c >= 0x80) {
      err = "unsupported byte (use half-width kana or ASCII)";
      return false;
    }

    if (is_alpha((char)c)) {
      size_t j = i + 1;
      while (j < raw.size() && is_word_char(raw[j])) j++;
      std::string word = raw.substr(i, j - i);
      std::string kana;
      if (romaji_to_kana(word, kana)) {
        if (!append_checked(out, kana)) {
          err = "text exceeds 1024 bytes";
          return false;
        }
      } else {
        if (!append_checked(out, word)) {
          err = "text exceeds 1024 bytes";
          return false;
        }
      }
      i = j;
      continue;
    }

    if (c < 0x20 || c == 0x7F) {
      i++;
      continue;
    }

    if (!append_checked(out, (const char*)&raw[i], 1)) {
      err = "text exceeds 1024 bytes";
      return false;
    }
    i++;
  }

  if (out.empty()) {
    err = "empty text";
    return false;
  }
  return true;
}

void split_chunks(const std::string& text, std::vector<std::string>& chunks) {
  chunks.clear();
  const size_t kMaxChars = 20;
  std::string cur;
  size_t chars = 0;

  for (size_t i = 0; i < text.size();) {
    unsigned char c = (unsigned char)text[i];
    size_t b = 1;
    if (c >= 0xF0) b = 4;
    else if (c >= 0xE0) b = 3;
    else if (c >= 0xC0) b = 2;
    if (i + b > text.size()) b = text.size() - i;

    bool punct = false;
    if (b == 1) {
      punct = (c == ' ' || c == ',' || c == '.' || c == '?' || c == '!');
    } else if (b == 3 && i + 2 < text.size()) {
      uint32_t cp = ((uint32_t)(c & 0x0F) << 12) |
                    ((uint32_t)((unsigned char)text[i + 1] & 0x3F) << 6) |
                    (uint32_t)((unsigned char)text[i + 2] & 0x3F);
      punct = (cp == 0x3001 || cp == 0x3002 || cp == 0xFF1F || cp == 0xFF01);
    }

    cur.append(text, i, b);
    i += b;
    chars++;
    if ((punct && chars >= 8) || chars >= kMaxChars) {
      chunks.push_back(cur);
      cur.clear();
      chars = 0;
    }
  }
  if (!cur.empty()) chunks.push_back(cur);
}

} // namespace talkjam
