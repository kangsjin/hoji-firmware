#include "printer.h"

#include <Arduino.h>

namespace {

struct GermanGlyph {
  uint8_t continuation;
  uint8_t rows[7];
};

// UTF-8 sequences beginning with C3, with bitmaps from the archived regression sketch.
constexpr GermanGlyph germanGlyphs[] = {
  {0xA4, {10, 0, 14, 1, 15, 17, 15}},     // ä
  {0xB6, {10, 0, 14, 17, 17, 17, 14}},    // ö
  {0xBC, {10, 0, 17, 17, 17, 19, 13}},    // ü
  {0x84, {10, 4, 10, 17, 31, 17, 17}},    // Ä
  {0x96, {10, 14, 17, 17, 17, 17, 14}},   // Ö
  {0x9C, {10, 0, 17, 17, 17, 17, 14}},    // Ü
  {0x9F, {14, 17, 18, 20, 18, 17, 22}},  // ß
};

const GermanGlyph* findGermanGlyph(uint8_t continuation) {
  for (const GermanGlyph& glyph : germanGlyphs) {
    if (glyph.continuation == continuation) {
      return &glyph;
    }
  }
  return nullptr;
}

void setCustomMode(bool enabled) {
  const uint8_t command[] = {0x1B, 0x25, static_cast<uint8_t>(enabled)};
  Serial2.write(command, sizeof(command));
}

void printGermanGlyph(const GermanGlyph& glyph) {
  setCustomMode(false);
  const uint8_t defineAt[] = {0x1B, 0x26, 0x03, 0x40, 0x40, 0x0C};
  Serial2.write(defineAt, sizeof(defineAt));

  // Three bands of eight rows. Each byte represents one column of a band.
  for (int band = 0; band < 3; ++band) {
    for (int x = 0; x < 12; ++x) {
      uint8_t column = 0;
      for (int bit = 0; bit < 8; ++bit) {
        const int y = band * 8 + bit;
        if (x >= 1 && x < 11 && y >= 2 && y < 23) {
          const int glyphX = (x - 1) / 2;
          const int glyphY = (y - 2) / 3;
          if (glyph.rows[glyphY] & (1 << (4 - glyphX))) {
            column |= 0x80 >> bit;
          }
        }
      }
      Serial2.write(column);
    }
  }

  Serial2.flush();
  delay(30);
  setCustomMode(true);
  Serial2.write(static_cast<uint8_t>('@'));
  Serial2.flush();
  delay(30);
  setCustomMode(false);
}

void printSafeText(const char* text) {
  if (text == nullptr) {
    return;
  }

  const auto* bytes = reinterpret_cast<const uint8_t*>(text);
  while (*bytes != 0) {
    const uint8_t current = *bytes++;
    if (current >= 0x20 && current <= 0x7E) {
      Serial2.write(current);
    } else if (current == '\n' || current == '\r') {
      if (current == '\r' && *bytes == '\n') {
        ++bytes;
      }
      Serial2.write('\n');
    } else if (current == 0xC3) {
      const GermanGlyph* glyph = findGermanGlyph(*bytes);
      if (glyph != nullptr) {
        printGermanGlyph(*glyph);
        ++bytes;
      }
    } else if (current == 0xE2 && bytes[0] == 0x80 && bytes[1] == 0x99) {
      Serial2.write(static_cast<uint8_t>(0x27));
      bytes += 2;
    }
  }

  Serial2.write('\n');
}

}  // namespace

void initializePrinter() {
  Serial2.begin(9600, SERIAL_8N1, -1, 17);
  delay(2000);

  const uint8_t reset[] = { 0x1B, 0x40 };
  Serial2.write(reset, sizeof(reset));
  Serial2.flush();
}

void printDocument(JsonArray lines) {
  for (JsonObject line : lines) {
    const char* text = line["text"] | "";
    const char* fontSize = line["fontSize"] | "normal";
    const char* align = line["align"] | "left";
    bool bold = line["bold"] | false;

    uint8_t alignment = 0;

    if (strcmp(align, "center") == 0) {
      alignment = 1;
    } else if (strcmp(align, "right") == 0) {
      alignment = 2;
    }

    uint8_t size = 0x00;

    if (strcmp(fontSize, "large") == 0) {
      size = 0x11;
    }

    Serial2.write(0x1B);
    Serial2.write(0x61);
    Serial2.write(alignment);

    Serial2.write(0x1B);
    Serial2.write(0x45);
    Serial2.write(bold ? 1 : 0);

    Serial2.write(0x1D);
    Serial2.write(0x21);
    Serial2.write(size);

    printSafeText(text);
  }

  Serial2.write(0x1B);
  Serial2.write(0x45);
  Serial2.write(0);

  Serial2.write(0x1D);
  Serial2.write(0x21);
  Serial2.write(0);

  Serial2.write('\n');
  Serial2.write('\n');
  Serial2.write('\n');

  Serial2.flush();
}
