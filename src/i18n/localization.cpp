// SPDX-License-Identifier: MIT
// Copyright (c) 2026 CHENG-AN PENG & I-FANG PENG
//
// Localisation table and UI font loading.
// To add a language: extend Language/LANG_COUNT, add a column to every row
// of LOC below, and add a probe codepoint in LoadUiFont().

#include "i18n/localization.h"

#include <algorithm>
#include <string>
#include <vector>

#include "core/compiler.h"

const char *const LOC[LOC_COUNT][LANG_COUNT] = {
    // 遊戲名稱四種語言一律顯示英文原名，不做在地化翻譯。
    // 商標型的專有名詞通常維持單一寫法比較好認，也省得同一款遊戲在不同語言
    // 底下看起來像兩款不同的東西。
    {"EMBER SCAR", "EMBER SCAR", "EMBER SCAR", "EMBER SCAR"},
    {"CREDITS", "資金", "資金", "자금"},
    {"DEPLOY", "出擊", "出撃", "출격"},
    {"STASH", "倉庫", "倉庫", "창고"},
    {"MARKET", "市場", "マーケット", "마켓"},
    {"[TAB] cycle sections", "[TAB] 切換頁籤", "[TAB] タブ切替",
     "[TAB] 탭 전환"},
    {"SELECT MODE", "選擇模式", "モード選択", "모드 선택"},
    {"SELECT ZONE", "選擇地圖", "マップ選択", "맵 선택"},
    {"TIER", "難度", "難度", "난이도"},
    {"Hostiles", "敵人", "敵", "적"},
    {"Boss", "頭目", "ボス", "보스"},
    {"LOCKED", "未解鎖", "未解放", "잠김"},
    {"Requires 3 raids + XP", "需三場戰局並達到 XP", "3回の出撃と必要XP",
     "3회 출격 및 XP 필요"},
    {"min raid", "分鐘戰局", "分の作戦", "분 작전"},
    {"TACTICAL PMC", "武裝特遣", "武装派遣", "무장 파견"},
    {"Full combat loadout", "全副武裝出擊", "完全武装で出撃", "완전 무장 출격"},
    {"Equipped gear from Stash", "攜帶倉庫配置的裝備", "倉庫の装備を携行",
     "창고 장비 휴대"},
    {"All hostiles engage on sight", "所有敵人主動交戰", "敵は発見次第交戦",
     "적이 즉시 교전"},
    {"COVERT OPS", "潛行滲透", "隠密潜入", "은밀 잠입"},
    {"Light loadout, stealth entry", "輕裝潛入", "軽装で潜入", "경장 잠입"},
    {"Weapon only, armor stays home", "只帶武器，護甲留倉庫",
     "武器のみ、装甲は倉庫", "무기만, 방어구는 창고"},
    {"Hostiles hold fire until provoked", "敵人未受挑釁不會開火",
     "挑発するまで敵は撃たない", "도발 전까지 사격 안 함"},
    {"EQUIPPED LOADOUT", "目前配置", "現在の装備", "현재 장비"},
    {"Weapon", "武器", "武器", "무기"},
    {"Armor", "護甲", "装甲", "방어구"},
    {"Helmet", "頭盔", "ヘルメット", "헬멧"},
    {"(none)", "（無）", "（なし）", "（없음）"},
    {"Click an item to equip it for your next deployment.",
     "點擊裝備即可配置到下次出擊。", "クリックで次回出撃に装備。",
     "클릭하여 다음 출격에 장착."},
    {"(empty - extract from a raid to bring loot back here)",
     "（空的 — 成功撤離才能把戰利品帶回來）",
     "（空 — 撤収成功で戦利品を持ち帰る）",
     "（비어 있음 — 탈출 성공 시 전리품 보관）"},
    {"EQUIP", "裝備", "装備", "장착"},
    {"BUY  (click to purchase - deducts credits, adds to Stash)",
     "購買（點擊購買，扣除資金並存入倉庫）",
     "購入（クリックで購入、資金を消費し倉庫へ）",
     "구매 (클릭 시 자금 차감 후 창고로)"},
    {"SELL VALUABLES", "出售值錢物品", "貴重品を売却", "귀중품 판매"},
    {"Sell all valuables for", "全部出售可得", "全て売却で", "전부 판매 시"},
    {"(no valuables in stash to sell)", "（倉庫裡沒有可出售的值錢物品）",
     "（売却できる貴重品なし）", "（판매할 귀중품 없음）"},
    {"Click a mode, or press 1 / 2 to deploy", "點選模式，或按 1 / 2 出擊",
     "モードを選択、または 1 / 2 で出撃", "모드 선택 또는 1 / 2 로 출격"},
    {"LANGUAGE", "語言", "言語", "언어"},
    {"[T] TRAINING RAID", "[T] 教學戰局", "[T] チュートリアル",
     "[T] 훈련 작전"},
    {"STATS", "戰績", "戦績", "전적"},
    {"Raids", "戰局", "出撃", "출격"},
    {"Eliminate %d hostiles", "擊殺 %d 名敵人", "敵を %d 体撃破",
     "적 %d 명 처치"},
    {"Extract with $%d of loot", "帶著 $%d 戰利品撤離",
     "$%d 相当の戦利品を持ち帰る", "$%d 상당 전리품 반출"},
    {"Extract without using a medkit", "不使用醫療包完成撤離",
     "メディキットを使わず撤収", "메디킷 없이 탈출"},
    {"CONTRACTS", "任務", "任務", "계약"},
    {"LOCKED - finish the training raid first", "未解鎖 — 請先完成引導教學局",
     "未解放 — 先にチュートリアルを完了", "잠김 — 먼저 훈련 작전을 완료하세요"},
    {"FIRST TIME: starts the training raid (no gear risked)",
     "首次遊玩：將進入引導教學局（不會損失裝備）",
     "初回：チュートリアルを開始（装備は失いません）",
     "첫 플레이: 훈련 작전 시작 (장비 손실 없음)"},
    {"SETTINGS", "設定", "設定", "설정"},
    {"KEY BINDINGS", "按鍵設定", "キー設定", "키 설정"},
    {"AUDIO", "音效", "オーディオ", "오디오"},
    {"Master Volume", "主音量", "マスター音量", "마스터 볼륨"},
    {"Mute", "靜音", "ミュート", "음소거"},
    {"Restore Defaults", "還原預設值", "初期設定に戻す", "기본값 복원"},
    {"Press any key...", "請按下任意鍵…", "キーを押してください…",
     "아무 키나 누르세요…"},
    {"Click a slot to rebind. DELETE clears it, ESC cancels.",
     "點擊欄位即可重新綁定。DELETE 清除、ESC 取消。",
     "枠をクリックで再設定。DELETE で消去、ESC で取消。",
     "칸을 클릭해 재설정. DELETE 삭제, ESC 취소."},
    {"ESC = cancel     DELETE = clear", "ESC = 取消     DELETE = 清除",
     "ESC = 取消     DELETE = 消去", "ESC = 취소     DELETE = 삭제"},
    {"OPERATION RECORD", "作戰紀錄", "作戦記録", "작전 기록"},
    {"Raids deployed", "出擊次數", "出撃回数", "출격 횟수"},
    {"Raids completed", "完成戰局", "完了した作戦", "완료한 작전"},
    {"Successful exfils", "成功撤離", "撤収成功", "성공한 철수"},
    {"Exfil success rate", "撤離成功率", "撤収成功率", "철수 성공률"},
    {"Total kills", "累計擊殺", "累計撃破", "누적 처치"},
    {"Best single raid", "單場最高收益", "単一作戦最高収益",
     "단일 작전 최고 수익"},
    {"Career XP", "生涯 XP", "通算 XP", "통산 XP"},
    {"EXFIL RATE", "撤離成功率", "撤収成功率", "철수 성공률"},
    {"ACHIEVEMENTS", "成就", "実績", "업적"},
    {"First Extraction", "首次撤離", "初撤収", "첫 철수"},
    {"Veteran - 50 kills", "老兵 — 擊殺 50 人", "ベテラン — 50体撃破",
     "베테랑 — 50명 처치"},
    {"Big Score - $50k raid", "大豐收 — 單場 $50k", "大収穫 — 単一作戦 $50k",
     "대박 — 단일 작전 $50k"},
    {"Boss Slayer", "頭目獵手", "ボスキラー", "보스 사냥꾼"},
};

const char *const LANG_NATIVE_NAME[LANG_COUNT] = {"EN", "中文", "日本語",
                                                  "한국어"};

namespace {

COLD std::vector<unsigned char> ExtractFontFromTtc(const unsigned char *data,
                                                   int size, int index = 0) {
  std::vector<unsigned char> out;
  if (data == nullptr || size < 16)
    return out;
  auto rdU16 = [&](unsigned o) -> unsigned {
    return ((unsigned)data[o] << 8) | data[o + 1];
  };
  auto rdU32 = [&](unsigned o) -> unsigned {
    return ((unsigned)data[o] << 24) | ((unsigned)data[o + 1] << 16) |
           ((unsigned)data[o + 2] << 8) | (unsigned)data[o + 3];
  };
  if (!(data[0] == 't' && data[1] == 't' && data[2] == 'c' && data[3] == 'f'))
    return out;
  unsigned numFonts = rdU32(8);
  if (index < 0 || (unsigned)index >= numFonts)
    return out;
  if (12u + 4u * (unsigned)(index + 1) > (unsigned)size)
    return out;
  unsigned dirOff = rdU32(12 + 4 * (unsigned)index);
  if (dirOff + 12u > (unsigned)size)
    return out;
  unsigned numTables = rdU16(dirOff + 4);
  if (numTables == 0 || numTables > 512)
    return out;
  unsigned recStart = dirOff + 12;
  if (recStart + 16u * numTables > (unsigned)size)
    return out;

  unsigned headerSize = 12 + 16 * numTables;
  unsigned total = headerSize;
  for (unsigned i = 0; i < numTables; ++i)
    total += (rdU32(recStart + 16 * i + 12) + 3u) & ~3u;
  out.resize(total, 0);

  auto wrU16 = [&](unsigned o, unsigned v) {
    out[o] = (unsigned char)((v >> 8) & 0xFF);
    out[o + 1] = (unsigned char)(v & 0xFF);
  };
  auto wrU32 = [&](unsigned o, unsigned v) {
    out[o] = (unsigned char)((v >> 24) & 0xFF);
    out[o + 1] = (unsigned char)((v >> 16) & 0xFF);
    out[o + 2] = (unsigned char)((v >> 8) & 0xFF);
    out[o + 3] = (unsigned char)(v & 0xFF);
  };

  wrU32(0, rdU32(dirOff));
  wrU16(4, numTables);
  wrU16(6, rdU16(dirOff + 6));
  wrU16(8, rdU16(dirOff + 8));
  wrU16(10, rdU16(dirOff + 10));

  unsigned writeAt = headerSize;
  for (unsigned i = 0; i < numTables; ++i) {
    unsigned src = recStart + 16 * i;
    unsigned tOff = rdU32(src + 8), tLen = rdU32(src + 12);
    if ((unsigned long long)tOff + tLen > (unsigned long long)size) {
      out.clear();
      return out;
    }
    unsigned dst = 12 + 16 * i;
    for (int b = 0; b < 4; ++b)
      out[dst + b] = data[src + b];
    wrU32(dst + 4, rdU32(src + 4));
    wrU32(dst + 8, writeAt);
    wrU32(dst + 12, tLen);
    std::copy(data + tOff, data + tOff + tLen, out.begin() + writeAt);
    writeAt += (tLen + 3u) & ~3u;
  }
  return out;
}

bool FontHasGlyph(const Font &f, int codepoint) {
  if (f.glyphs == nullptr || f.recs == nullptr || f.glyphCount <= 0)
    return false;
  int gi = GetGlyphIndex(f, codepoint);
  if (gi < 0 || gi >= f.glyphCount || f.glyphs[gi].value != codepoint)
    return false;
  return (f.recs[gi].width > 0.0f && f.recs[gi].height > 0.0f);
}

Font LoadUiFontFromPath(const char *path, int px, int *cps, int cpCount) {
  Font f{};
  int dataSize = 0;
  unsigned char *fileData = LoadFileData(path, &dataSize);
  if (fileData == nullptr || dataSize <= 0)
    return f;
  const char *ext = GetFileExtension(path);
  bool isTtc = (ext != nullptr) &&
               (TextIsEqual(ext, ".ttc") || TextIsEqual(ext, ".TTC"));
  if (isTtc) {
    std::vector<unsigned char> ttf = ExtractFontFromTtc(fileData, dataSize, 0);
    if (!ttf.empty())
      f = LoadFontFromMemory(".ttf", ttf.data(), (int)ttf.size(), px, cps,
                             cpCount);
  } else {

    f = LoadFontFromMemory(".ttf", fileData, dataSize, px, cps, cpCount);
  }
  UnloadFileData(fileData);
  return f;
}

} // namespace

void LoadUiFont() {

  static const char *candidates[] = {

      "C:/Windows/Fonts/msjh.ttc",
      "C:/Windows/Fonts/msyh.ttc",
      "C:/Windows/Fonts/meiryo.ttc",
      "C:/Windows/Fonts/simsun.ttc",
      "C:/Windows/Fonts/kaiu.ttf",
      "C:/Windows/Fonts/malgun.ttf",

      "/System/Library/Fonts/PingFang.ttc",
      "/System/Library/Fonts/Hiragino Sans GB.ttc",

      "/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc",
      "/usr/share/fonts/truetype/noto/NotoSansCJK-Regular.ttc",
      "/usr/share/fonts/opentype/noto/NotoSansCJKtc-Regular.otf",
      "/usr/share/fonts/truetype/wqy/wqy-microhei.ttc",

      "ui_font.ttf",
      "ui_font.ttc",
      "ui_font.otf",
  };

  std::string all;
  for (int k = 0; k < LOC_COUNT; ++k)
    for (int l = 0; l < LANG_COUNT; ++l)
      all += LOC[k][l];
  AppendExtraGlyphs(all);
  for (int l = 0; l < LANG_COUNT; ++l)
    all += LANG_NATIVE_NAME[l];

  all += "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789"
         " $%()[]-_/:.,+x*'\"!?#";

  int cpCount = 0;
  int *codepoints = LoadCodepoints(all.c_str(), &cpCount);
  if (!codepoints || cpCount <= 0) {
    g_uiFontReady = false;
    return;
  }

  const int PROBE_ZH = 0x64A4, PROBE_JA = 0x30D7, PROBE_KO = 0xC775;

  Font best{};
  bool found = false;
  for (const char *path : candidates) {
    if (!FileExists(path))
      continue;
    Font f = LoadUiFontFromPath(path, 32, codepoints, cpCount);
    bool zh = FontHasGlyph(f, PROBE_ZH);
    bool ja = FontHasGlyph(f, PROBE_JA);
    bool ko = FontHasGlyph(f, PROBE_KO);
    if (zh || ja || ko) {
      best = f;
      found = true;
      g_langAvail[(int)Language::ZH] = zh;
      g_langAvail[(int)Language::JA] = ja;
      g_langAvail[(int)Language::KO] = ko;
      break;
    }

    if (f.texture.id != 0 && f.texture.id != GetFontDefault().texture.id)
      UnloadFont(f);
  }
  UnloadCodepoints(codepoints);

  if (found) {
    g_uiFont = best;
    g_uiFontReady = true;

    SetTextureFilter(g_uiFont.texture, TEXTURE_FILTER_BILINEAR);
  } else {
    g_uiFontReady = false;

    g_lang = Language::EN;
  }
}

void DrawTextL(const char *text, int x, int y, int size, Color color) {
  if (g_uiFontReady) {
    DrawTextEx(g_uiFont, text, {(float)x, (float)y}, (float)size, 1.0f, color);
  } else {
    DrawText(text, x, y, size, color);
  }
}

int MeasureTextL(const char *text, int size) {
  if (g_uiFontReady)
    return (int)MeasureTextEx(g_uiFont, text, (float)size, 1.0f).x;
  return MeasureText(text, size);
}

void UnloadUiFont() {
  if (!g_uiFontReady)
    return;
  // GetFontDefault() is owned by raylib; unloading it would double-free.
  if (g_uiFont.texture.id != 0 &&
      g_uiFont.texture.id != GetFontDefault().texture.id)
    UnloadFont(g_uiFont);
  g_uiFont = Font{};
  g_uiFontReady = false;
}
