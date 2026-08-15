#include "pet_game_gacha.h"
#include "pet_state.h"
#include "plat/plat.h"

#include <cstdio>
#include <cstring>

extern const lv_font_t ui_font;

namespace pet {

static const char *TAG = "gacha";

// ---- static data -----------------------------------------------------------

const GachaGame::CardDef GachaGame::kCards[kRarities][kPerRarity] = {
    { {"Bread",   "br", 0xFFB300, 5}, {"Apple",   "ap", 0xF4511E, 5},
      {"Fish",    "fi", 0x42A5F5, 5}, {"Leaf",    "lf", 0x66BB6A, 5},
      {"Cup",     "cu", 0xAB47BC, 5}, {"Star",    "st", 0xFFA726, 5} },
    { {"Cake",    "ck", 0xEC407A, 15}, {"Shine",   "sh", 0xFFEE58, 15},
      {"Coin",    "co", 0xFFCA28, 15}, {"Gem",     "gm", 0x26A69A, 15},
      {"Hat",     "ht", 0x8D6E63, 15}, {"Bow",     "bw", 0xEF5350, 15} },
    { {"Crown",   "cr", 0xFFB300, 50}, {"Bell",    "bl", 0xD4E157, 50},
      {"Mask",    "mk", 0x7E57C2, 50}, {"Lyre",    "lr", 0x5C6BC0, 50},
      {"Wing",    "wg", 0x29B6F6, 50}, {"Heart",   "hr", 0xEF5350, 50} },
    { {"Phoenix", "ph", 0xFF6F00, 200}, {"Unicorn", "un", 0xE1BEE7, 200},
      {"Dragon",  "dr", 0xC62828, 200}, {"Kraken",  "kr", 0x1565C0, 200},
      {"Comet",   "co", 0x00B8D4, 200}, {"Aurora",  "au", 0x00BFA5, 200} },
    { {"Galaxies","ga", 0xFFD600, 1000}, {"Time",    "ti", 0xF57F17, 1000},
      {"Nebula",  "nb", 0x4527A0, 1000}, {"Eternal", "et", 0x1A237E, 1000},
      {"Origin",  "og", 0x4A148C, 1000}, {"Void",    "vd", 0x000000, 1000} },
};

const char *GachaGame::kRarityName[kRarities] = {
    "Common", "Uncommon", "Rare", "Epic", "Legendary",
};

const int GachaGame::kWeights[kRarities] = {60, 85, 95, 99, 100};

// ---- singleton -------------------------------------------------------------

GachaGame &GachaGame::instance() noexcept
{
    static GachaGame s;
    return s;
}

// ---- persistence -----------------------------------------------------------

void GachaGame::album_load()
{
    if (album_loaded_) return;
    size_t sz = sizeof(album_);
    if (plat::kv_get_blob("gacha_album", "owned", album_, &sz) != plat::KErr::Ok) {
        memset(album_, 0, sizeof(album_));
    }
    album_loaded_ = true;
}

void GachaGame::album_save()
{
    plat::kv_set_blob("gacha_album", "owned", album_, sizeof(album_));
    plat::kv_commit("gacha_album");
}

// ---- pull logic ------------------------------------------------------------

int GachaGame::rarity_pick()
{
    int r = plat::random_u32() % 100;
    for (int i = 0; i < kRarities; i++) {
        if (r < kWeights[i]) return i;
    }
    return 0;
}

int GachaGame::pull_one()
{
    auto &self = instance();
    self.album_load();
    int rarity = self.rarity_pick();
    int idx = plat::random_u32() % kPerRarity;
    int slot = rarity * kPerRarity + idx;
    self.album_[slot] = 1;
    self.album_save();
    const CardDef &c = kCards[rarity][idx];
    Pet::instance().add_coins(c.coin_reward);
    plat::log_i(TAG, "Pulled: %s (%s) -> +%d coins", c.name, kRarityName[rarity], c.coin_reward);
    return rarity;
}

// ---- UI helpers ------------------------------------------------------------

void GachaGame::set_card_display(const CardDef &c, const char *rarity)
{
    lv_obj_set_style_bg_color(ctx_.card_bg, lv_color_hex(c.color), 0);
    lv_label_set_text(ctx_.card_icon, c.icon);
    char buf[64];
    snprintf(buf, sizeof(buf), "%s\n[%s]\n+%d coins", c.name, rarity, c.coin_reward);
    lv_label_set_text(ctx_.card_label, buf);
}

void GachaGame::anim_tick()
{
    if (!ctx_.anim_in_progress) return;
    ctx_.anim_ticks++;
    if (ctx_.anim_ticks < 12) {
        int r = plat::random_u32() % kRarities;
        int i = plat::random_u32() % kPerRarity;
        char rname[16];
        snprintf(rname, sizeof(rname), "%s", kRarityName[r]);
        set_card_display(kCards[r][i], rname);
    } else {
        const CardDef &c = kCards[ctx_.anim_last_rarity][ctx_.anim_last_idx];
        set_card_display(c, kRarityName[ctx_.anim_last_rarity]);
        ctx_.anim_in_progress = false;
        ctx_.anim_showing_result = true;
        lv_obj_clear_state(ctx_.pull_btn, LV_STATE_DISABLED);
    }
}

void GachaGame::on_anim_timer(lv_timer_t *t)
{
    static_cast<GachaGame *>(lv_timer_get_user_data(t))->anim_tick();
}

void GachaGame::on_pull(lv_event_t *e)
{
    (void)e;
    auto &self = instance();
    if (self.ctx_.anim_in_progress) return;
    if (!Pet::instance().spend_coins(kPullCost)) {
        lv_label_set_text(self.ctx_.info_label, "需要10金币");
        return;
    }
    int rarity = self.rarity_pick();
    int idx = plat::random_u32() % kPerRarity;
    int slot = rarity * kPerRarity + idx;
    self.album_[slot] = 1;
    self.album_save();
    const CardDef &c = kCards[rarity][idx];
    Pet::instance().add_coins(c.coin_reward);

    self.ctx_.anim_last_rarity = rarity;
    self.ctx_.anim_last_idx = idx;
    self.ctx_.anim_ticks = 0;
    self.ctx_.anim_in_progress = true;
    lv_obj_add_state(self.ctx_.pull_btn, LV_STATE_DISABLED);

    char buf[48];
    snprintf(buf, sizeof(buf), "抽取中...");
    lv_label_set_text(self.ctx_.info_label, buf);
}

void GachaGame::open_album()
{
    if (ctx_.album_panel) return;
    album_load();

    int owned_count = 0;
    for (int i = 0; i < kAlbumSlots; i++) if (album_[i]) owned_count++;

    lv_obj_t *panel = lv_obj_create(ctx_.root);
    lv_obj_set_size(panel, 320, 208);
    lv_obj_set_pos(panel, 0, 0);
    lv_obj_set_style_bg_color(panel, lv_color_hex(0x101010), 0);
    lv_obj_set_style_border_width(panel, 0, 0);
    lv_obj_set_style_pad_all(panel, 0, 0);
    lv_obj_move_foreground(panel);

    lv_obj_t *title = lv_label_create(panel);
    lv_obj_set_style_text_font(title, &ui_font, 0);
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    char tbuf[32];
    snprintf(tbuf, sizeof(tbuf), "图鉴 %d / %d", owned_count, kAlbumSlots);
    lv_label_set_text(title, tbuf);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 4);

    lv_obj_t *close_btn = lv_button_create(panel);
    lv_obj_set_size(close_btn, 40, 26);
    lv_obj_align(close_btn, LV_ALIGN_TOP_RIGHT, -4, 2);
    lv_obj_set_style_bg_color(close_btn, lv_color_hex(0x37474F), 0);
    lv_obj_t *close_lbl = lv_label_create(close_btn);
    lv_label_set_text(close_lbl, "X");
    lv_obj_center(close_lbl);
    lv_obj_add_event_cb(close_btn, [](lv_event_t *ev) {
        (void)ev;
        instance().close_album();
    }, LV_EVENT_CLICKED, nullptr);

    // 6 x 5 grid of all card slots; owned = colored + icon, else "?".
    const int cols = 6;
    const int cw = 44, ch = 30, gx = 6, gy = 3, x0 = 8, y0 = 34;
    for (int i = 0; i < kAlbumSlots; i++) {
        int col = i % cols;
        int row = i / cols;
        lv_obj_t *cell = lv_button_create(panel);
        lv_obj_set_size(cell, cw, ch);
        lv_obj_set_pos(cell, x0 + col * (cw + gx), y0 + row * (ch + gy));
        lv_obj_set_style_radius(cell, 6, 0);
        lv_obj_t *lbl = lv_label_create(cell);
        lv_obj_set_style_text_font(lbl, &ui_font, 0);
        lv_obj_set_style_text_color(lbl, lv_color_white(), 0);
        lv_obj_center(lbl);
        if (album_[i]) {
            const CardDef &c = kCards[i / kPerRarity][i % kPerRarity];
            lv_obj_set_style_bg_color(cell, lv_color_hex(c.color), 0);
            lv_label_set_text(lbl, c.icon);
        } else {
            lv_obj_set_style_bg_color(cell, lv_color_hex(0x2A2A2A), 0);
            lv_label_set_text(lbl, "?");
        }
    }

    ctx_.album_panel = panel;
}

void GachaGame::close_album()
{
    if (!ctx_.album_panel) return;
    lv_obj_del(ctx_.album_panel);
    ctx_.album_panel = nullptr;
}

void GachaGame::on_album(lv_event_t *e)
{
    (void)e;
    auto &self = instance();
    if (self.ctx_.album_panel) {
        self.close_album();
    } else {
        self.open_album();
    }
}

// ---- build / destroy -------------------------------------------------------

lv_obj_t *GachaGame::build(lv_obj_t *parent)
{
    auto &self = instance();
    self.ctx_ = Ctx{};
    self.album_load();

    self.ctx_.root = lv_obj_create(parent);
    lv_obj_set_size(self.ctx_.root, 320, 208);
    lv_obj_set_style_bg_color(self.ctx_.root, lv_color_black(), 0);
    lv_obj_set_style_border_width(self.ctx_.root, 0, 0);
    lv_obj_set_style_pad_all(self.ctx_.root, 0, 0);

    lv_obj_t *title = lv_label_create(self.ctx_.root);
    lv_obj_set_style_text_font(title, &ui_font, 0);
    lv_obj_set_style_text_color(title, lv_color_white(), 0);
    lv_label_set_text(title, "抽卡机");
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 4);

    self.ctx_.card_bg = lv_obj_create(self.ctx_.root);
    lv_obj_set_size(self.ctx_.card_bg, 140, 110);
    lv_obj_align(self.ctx_.card_bg, LV_ALIGN_TOP_LEFT, 20, 30);
    lv_obj_set_style_bg_color(self.ctx_.card_bg, lv_color_hex(0x37474F), 0);
    lv_obj_set_style_border_width(self.ctx_.card_bg, 0, 0);
    lv_obj_set_style_radius(self.ctx_.card_bg, 12, 0);

    self.ctx_.card_icon = lv_label_create(self.ctx_.card_bg);
    lv_obj_set_style_text_font(self.ctx_.card_icon, &lv_font_montserrat_20, 0);
    lv_obj_set_style_text_color(self.ctx_.card_icon, lv_color_white(), 0);
    lv_label_set_text(self.ctx_.card_icon, "?");
    lv_obj_align(self.ctx_.card_icon, LV_ALIGN_TOP_MID, 0, 6);

    self.ctx_.card_label = lv_label_create(self.ctx_.card_bg);
    lv_obj_set_style_text_font(self.ctx_.card_label, &ui_font, 0);
    lv_obj_set_style_text_color(self.ctx_.card_label, lv_color_white(), 0);
    lv_label_set_text(self.ctx_.card_label, "点抽卡");
    lv_obj_align(self.ctx_.card_label, LV_ALIGN_BOTTOM_MID, 0, -6);

    self.ctx_.info_label = lv_label_create(self.ctx_.root);
    lv_obj_set_style_text_font(self.ctx_.info_label, &ui_font, 0);
    lv_obj_set_style_text_color(self.ctx_.info_label, lv_color_hex(0xFFD54F), 0);
    lv_label_set_text(self.ctx_.info_label, "10金币/抽");
    lv_obj_align(self.ctx_.info_label, LV_ALIGN_TOP_LEFT, 180, 40);

    self.ctx_.pull_btn = lv_button_create(self.ctx_.root);
    lv_obj_set_size(self.ctx_.pull_btn, 120, 50);
    lv_obj_align(self.ctx_.pull_btn, LV_ALIGN_TOP_LEFT, 180, 70);
    lv_obj_set_style_bg_color(self.ctx_.pull_btn, lv_color_hex(0xD32F2F), 0);
    lv_obj_t *pl = lv_label_create(self.ctx_.pull_btn);
    lv_label_set_text(pl, "抽卡\n(10金)");
    lv_obj_set_style_text_font(pl, &ui_font, 0);
    lv_obj_center(pl);
    lv_obj_add_event_cb(self.ctx_.pull_btn, on_pull, LV_EVENT_CLICKED, nullptr);

    self.ctx_.album_btn = lv_button_create(self.ctx_.root);
    lv_obj_set_size(self.ctx_.album_btn, 120, 36);
    lv_obj_align(self.ctx_.album_btn, LV_ALIGN_TOP_LEFT, 180, 140);
    lv_obj_set_style_bg_color(self.ctx_.album_btn, lv_color_hex(0x1976D2), 0);
    lv_obj_t *al = lv_label_create(self.ctx_.album_btn);
    lv_label_set_text(al, "图鉴");
    lv_obj_set_style_text_font(al, &ui_font, 0);
    lv_obj_center(al);
    lv_obj_add_event_cb(self.ctx_.album_btn, on_album, LV_EVENT_CLICKED, nullptr);

    self.ctx_.anim_timer = lv_timer_create(on_anim_timer, 25, &self);

    return self.ctx_.root;
}

void GachaGame::destroy(lv_obj_t *root)
{
    auto &self = instance();
    if (self.ctx_.anim_timer) {
        lv_timer_del(self.ctx_.anim_timer);
        self.ctx_.anim_timer = nullptr;
    }
    self.ctx_ = Ctx{};
    if (root) lv_obj_del(root);
}

} // namespace pet
