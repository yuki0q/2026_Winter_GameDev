#include "ItemManager.h"
#include <algorithm>
#include <cfloat>
#include <cstdio>
#include <cstring>
#include "../../../Manager/InputManager.h"
#include "../../../Manager/SceneManager.h"
#include "../../../Manager/ResourceManager.h"
#include "../Charactor/Player.h"
#include "../../Collider/ColliderCapsule.h"
#include "ItemHpPotion.h"
#include "ItemGold.h"
#include "ItemJewel.h"
#include "ItemWeapon.h"

namespace
{
    // ドロップしたアイテムを出す高さ（敵の足元から）
    const float DROP_OFFSET_Y = 60.0f;

    // プロンプトをアイテムの何ユニット上に出すか
    const float PROMPT_OFFSET_Y = 100.0f;

    // プロンプトの背景の余白
    const int PROMPT_PADDING = 8;

    // バッグの操作キー
    const int BAG_KEY = KEY_INPUT_B;

    // バッグ画面のレイアウト
    const int BAG_PANEL_W = 560;
    const int BAG_PANEL_H = 440;
    const int BAG_ROW_H = 36;
    const int BAG_ROW_MARGIN = 24;
    const int BAG_TITLE_FONT_SIZE = 28;
    const int BAG_TEXT_FONT_SIZE = 22;
    const int BAG_HINT_FONT_SIZE = 18;

    // バッグ画面のメッセージを出しておく時間（秒）
    const float BAG_MESSAGE_TIME = 2.0f;

    // 入手メッセージの表示時間（秒）と最大表示件数
    const float PICKUP_MESSAGE_TIME = 2.5f;
    const size_t PICKUP_MESSAGE_MAX = 4;
    const int PICKUP_MSG_PADDING_X = 14;
    const int PICKUP_MSG_PADDING_Y = 6;
    const int PICKUP_MSG_MARGIN_RIGHT = 24;
    const int PICKUP_MSG_MARGIN_BOTTOM = 24;
    const int PICKUP_MSG_GAP_Y = 8;
}

ItemManager::ItemManager(void) 
    :
    fontHandle_(),
    resMng_(ResourceManager::GetInstance()),
    isStickDownOld(),
    isStickUpOld()
{
}

ItemManager::~ItemManager(void) 
{
}

void ItemManager::Init(void) 
{
    fontHandle_ = resMng_.Load(ResourceManager::SRC::FONT_LIGHT_NOVEL_POP).handleId_;
}

void ItemManager::Update(void)
{
    for (auto& item : items_)
    {
        if (item && !item->IsCollected())
        {
            item->Update();
        }
    }

    // 入手メッセージの表示タイマー更新
    const float dt = SceneManager::GetInstance().GetDeltaTime();
    for (auto& msg : pickupMessages_)
    {
        msg.timer -= dt;
    }
    pickupMessages_.erase(
        std::remove_if(pickupMessages_.begin(), pickupMessages_.end(),
            [](const PickupMessage& msg) { return msg.timer <= 0.0f; }),
        pickupMessages_.end()
    );
}

void ItemManager::Draw(void)
{
    for (auto& item : items_)
    {
        if (item && !item->IsCollected())
        {
            item->Draw();
        }
    }
}

void ItemManager::Release(void)
{
    for (auto& item : items_)
    {
        if (item) item->Release();
    }
    items_.clear();
    pickableItem_ = nullptr;
    pickupMessages_.clear();
    bag_.Clear();
    isBagOpen_ = false;
    bagCursor_ = 0;
}

void ItemManager::AddPickupMessage(const std::string& itemName)
{
    const std::string name = itemName.empty() ? "アイテム" : itemName;
    pickupMessages_.push_back({ name + "を入手した", PICKUP_MESSAGE_TIME });

    // 上限を超えたら古いものから消す
    if (pickupMessages_.size() > PICKUP_MESSAGE_MAX)
    {
        pickupMessages_.erase(pickupMessages_.begin());
    }
}

std::shared_ptr<ItemBase> ItemManager::CreateItem(ItemBase::TYPE type,
    const VECTOR& pos, const VECTOR& scl, const VECTOR& rot) const
{
    if (type == ItemBase::TYPE::HP_POTION)
    {
        return std::make_shared<ItemHpPotion>(pos, scl, rot);
    }
    else if (type == ItemBase::TYPE::GOLD)
    {
        return std::make_shared<ItemGold>(pos, scl, rot);
    }
    else if (type == ItemBase::TYPE::JEWEL)
    {
        return std::make_shared<ItemJewel>(pos, scl, rot);
    }
    else if (type == ItemBase::TYPE::WEAPON_SWORD ||
        type == ItemBase::TYPE::WEAPON_GREAT_SWORD)
    {
        // 武器（装備品）。どの武器かは item_param.csv の weapon 列で決まる
        return std::make_shared<ItemWeapon>(type, pos, scl, rot);
    }

    return nullptr;
}

void ItemManager::SpawnItem(ItemBase::TYPE type, const VECTOR& pos, const VECTOR& scl, const VECTOR& rot)
{
    std::shared_ptr<ItemBase> newItem = CreateItem(type, pos, scl, rot);

    if (newItem)
    {
        newItem->Init();
        items_.push_back(newItem);
    }
}

void ItemManager::SpawnItem(ItemBase::TYPE type, const VECTOR& pos)
{
    const ItemParam param = ItemDataTable::GetParam(ItemBase::TypeToName(type));
    SpawnItem(type, pos,
        VGet(param.scale, param.scale, param.scale), VGet(0.0f, 0.0f, 0.0f));
}

void ItemManager::SpawnFromCsv(const std::string& timing)
{
    for (const auto& spawn : ItemDataTable::GetSpawns())
    {
        if (spawn.timing != timing) continue;

        ItemBase::TYPE type;
        if (!ItemBase::NameToType(spawn.type, type))
        {
            // 未知のアイテム種別はスキップ
            continue;
        }
        SpawnItem(type, spawn.pos);
    }
}

void ItemManager::DropFromEnemy(const std::string& enemyName, const VECTOR& enemyPos)
{
    for (const auto& drop : ItemDataTable::GetDrops())
    {
        if (drop.enemy != enemyName) continue;

        // ドロップ率(%)の判定（100 なら必ずドロップ、0 なら出ない）
        if (GetRand(99) >= drop.rate) continue;

        ItemBase::TYPE type;
        if (!ItemBase::NameToType(drop.item, type)) continue;

        SpawnItem(type, VAdd(enemyPos, VGet(0.0f, DROP_OFFSET_Y, 0.0f)));
    }
}

void ItemManager::CheckCollection(std::shared_ptr<Player> player)
{
    // 拾える対象は毎フレーム探し直す
    pickableItem_ = nullptr;

    if (!player) return;

    // プレイヤーのカプセルコライダを取得
    const auto* playerCapsule = dynamic_cast<const ColliderCapsule*>(
        player->GetOwnCollider(static_cast<int>(CharactorBase::COLLIDER_TYPE::CAPSULE))
        );
    if (!playerCapsule) return;

    VECTOR playerCenter = playerCapsule->GetCenter();
    float playerRadius = playerCapsule->GetRadius();

    // プレイヤーと各アイテムの距離をチェック
    float nearestDistSq = FLT_MAX;
    for (auto& item : items_)
    {
        if (!item || item->IsCollected()) continue;

        VECTOR diff = VSub(playerCenter, item->GetTransform().pos);
        float distSq = VDot(diff, diff);

        // 拾える範囲は、アイテムごとの pickupRange（item_param.csv）
        float pickRange = playerRadius + item->GetParam().pickupRange;

        if (distSq <= pickRange * pickRange && distSq < nearestDistSq)
        {
            nearestDistSq = distSq;
            pickableItem_ = item;
        }
    }

    // 拾える物が無ければ終了
    if (!pickableItem_) return;

    const bool isStorable = pickableItem_->IsStorable();

    // バッグに入れる物は、空きが無ければ拾えない（プロンプトは「バッグがいっぱい」になる）
    if (isStorable && !bag_.CanAdd(pickableItem_->GetItemType())) return;

    // Fキーが押された時だけ拾う
    auto const& ins = InputManager::GetInstance();
    bool IsPickUp = ins.IsActionTrgDown(InputManager::ACTION::PICK_UP);
    if (!IsPickUp) return;

    if (isStorable)
    {
        // バッグに収納（使う時に効果を発動する）
        bag_.Add(pickableItem_->GetItemType());
    }
    else
    {
        // 収納しないアイテムは、拾った瞬間に効果を発動
        pickableItem_->OnApplyEffect(player);

        // ItemGold を取った事を記録（GameScene がクリア遷移に使う）
        if (pickableItem_->GetItemType() == ItemBase::TYPE::GOLD)
        {
            isGoldCollected_ = true;
        }
    }

    // 画面右下に「○○を入手した」通知を追加
    AddPickupMessage(pickableItem_->GetParam().name);

    // ワールド上のアイテムは取得済みにして消す
    pickableItem_->SetCollected(true);
    pickableItem_ = nullptr;

    // 取得済みのアイテムをリストから安全に削除
    items_.erase(
        std::remove_if(items_.begin(), items_.end(), [](const std::shared_ptr<ItemBase>& item) {
            if (!item || item->IsCollected())
            {
                if (item) item->Release();
                return true;
            }
            return false;
            }),
        items_.end()
    );
}

void ItemManager::DrawPickupMessages(void) const
{
    if (pickupMessages_.empty()) return;

    int screenW = 0, screenH = 0;
    GetDrawScreenSize(&screenW, &screenH);

    const int fontSize = GetFontSizeToHandle(fontHandle_);
    const int boxH = fontSize + PICKUP_MSG_PADDING_Y * 2;

    // 最新のメッセージが一番下（右下基準）になるよう下から上へ並べて描画
    int currentBottomY = screenH - PICKUP_MSG_MARGIN_BOTTOM;

    for (auto it = pickupMessages_.rbegin(); it != pickupMessages_.rend(); ++it)
    {
        const std::string& text = it->text;
        const int textW = GetDrawStringWidthToHandle(
            text.c_str(), static_cast<int>(text.size()), fontHandle_);

        const int boxW = textW + PICKUP_MSG_PADDING_X * 2;
        const int boxRight = screenW - PICKUP_MSG_MARGIN_RIGHT;
        const int boxLeft = boxRight - boxW;
        const int boxTop = currentBottomY - boxH;

        // 消える直前（残り0.5秒）はフェードアウトさせる
        float alphaRate = (it->timer < 0.5f) ? (it->timer / 0.5f) : 1.0f;
        alphaRate = std::clamp(alphaRate, 0.0f, 1.0f);

        SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(180 * alphaRate));
        DrawBox(boxLeft, boxTop, boxRight, currentBottomY, GetColor(15, 18, 28), TRUE);

        SetDrawBlendMode(DX_BLENDMODE_ALPHA, static_cast<int>(255 * alphaRate));
        DrawBox(boxLeft, boxTop, boxRight, currentBottomY, GetColor(220, 200, 120), FALSE);
        DrawStringToHandle(
            boxLeft + PICKUP_MSG_PADDING_X,
            boxTop + PICKUP_MSG_PADDING_Y,
            text.c_str(),
            GetColor(255, 255, 255),
            fontHandle_);

        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

        currentBottomY = boxTop - PICKUP_MSG_GAP_Y;
    }
}

void ItemManager::DrawPickupPrompt(void) const
{
    if (!pickableItem_) return;

    // アイテムの少し上のワールド座標を、画面座標へ変換
    VECTOR worldPos = VAdd(pickableItem_->GetTransform().pos, VGet(0.0f, PROMPT_OFFSET_Y, 0.0f));
    VECTOR screenPos = ConvWorldPosToScreenPos(worldPos);

    // カメラの後ろや描画範囲外なら表示しない
    if (screenPos.z <= 0.0f || screenPos.z >= 1.0f) return;

    // バッグがいっぱいで拾えない場合は、その旨を表示
    const bool isFull = pickableItem_->IsStorable() &&
        !bag_.CanAdd(pickableItem_->GetItemType());

    if (GetJoypadNum() == 0) {
        const char* text = isFull ? "バッグがいっぱい" : "[F] 拾う";

        int width = GetDrawStringWidth(text, static_cast<int>(std::strlen(text)));
        int height = GetFontSize();

        int x = static_cast<int>(screenPos.x) - width / 2;
        int y = static_cast<int>(screenPos.y) - height / 2;

        // 半透明の背景
        SetDrawBlendMode(DX_BLENDMODE_ALPHA, 160);
        DrawBox(x - PROMPT_PADDING, y - PROMPT_PADDING / 2,
            x + width + PROMPT_PADDING, y + height + PROMPT_PADDING / 2,
            GetColor(0, 0, 0), TRUE);
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

        DrawStringToHandle(x, y, text, isFull ? GetColor(255, 120, 120) : GetColor(255, 255, 255), fontHandle_);
    }
    else
    {
        const char* text = isFull ? "バッグがいっぱい" : "[X] 拾う";

        int width = GetDrawStringWidth(text, static_cast<int>(std::strlen(text)));
        int height = GetFontSize();

        int x = static_cast<int>(screenPos.x) - width / 2;
        int y = static_cast<int>(screenPos.y) - height / 2;

        // 半透明の背景
        SetDrawBlendMode(DX_BLENDMODE_ALPHA, 160);
        DrawBox(x - PROMPT_PADDING, y - PROMPT_PADDING / 2,
            x + width + PROMPT_PADDING, y + height + PROMPT_PADDING / 2,
            GetColor(0, 0, 0), TRUE);
        SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);

        DrawStringToHandle(x, y, text, isFull ? GetColor(255, 120, 120) : GetColor(255, 255, 255), fontHandle_);
        //DrawString(x, y, text, isFull ? GetColor(255, 120, 120) : GetColor(255, 255, 255));
    }
}

void ItemManager::UpdateBag(std::shared_ptr<Player> player)
{
    auto& ins = InputManager::GetInstance();
    bool IsPickUp = ins.IsActionTrgDown(InputManager::ACTION::PICK_UP);
    bool IsBag = ins.IsActionTrgDown(InputManager::ACTION::OPEN_BAG);
    bool IsPause = ins.IsActionTrgDown(InputManager::ACTION::PAUSE);
    bool IsScene = ins.IsActionTrgDown(InputManager::ACTION::PARRY);

    // メッセージの表示時間を進める（バッグを開いている間はゲームが止まっているので、実時間で数える）
    if (bagMessageTimer_ > 0.0f)
    {
        bagMessageTimer_ -= SceneManager::GetInstance().GetDeltaTime();
        if (bagMessageTimer_ <= 0.0f)
        {
            bagMessage_.clear();
        }
    }

    // 開閉
    if (IsBag)
    {
        isBagOpen_ = !isBagOpen_;

        if (isBagOpen_)
        {
            // 開いた時に、今の装備の表示名を取得しておく
            RefreshEquippedLabel(player);
        }

        // 開く時は、カーソルを範囲内に収める
        int maxIndex = bag_.GetSlotNum() - 1;
        if (bagCursor_ > maxIndex)
        {
            bagCursor_ = maxIndex > 0 ? maxIndex : 0;
        }
        return;
    }

    if (!isBagOpen_) return;

    // ESC でも閉じる（GameScene 側では、バッグ操作中のフレームはポーズ判定をしない）
    if (IsPause)
    {
        isBagOpen_ = false;
        return;
    }

    const int slotNum = bag_.GetSlotNum();
    if (slotNum <= 0) return;
    // 接続されているゲームパッド１の情報を取得
    InputManager::JOYPAD_IN_STATE padState =
        ins.GetJPadInputState(InputManager::JOYPAD_NO::PAD1);

    VECTOR inputDir = ins.GetDirectionXZAKey(padState.AKeyLX, padState.AKeyLY);

    // スティックが上/下に一定以上倒されているかの判定フラグ
    // (inputDir.z > 0.5f が「上」、inputDir.z < -0.5f が「下」になります)
    bool isStickUpNow = (inputDir.z > 0.5f);
    bool isStickDownNow = (inputDir.z < -0.5f);

    // カーソル移動（上下でループ）
    if ((isStickUpNow && !isStickUpOld) || ins.IsTrgDown(KEY_INPUT_W))
    {
        bagCursor_ = (bagCursor_ - 1 + slotNum) % slotNum;
    }
    if ((isStickDownNow && !isStickDownOld) || ins.IsTrgDown(KEY_INPUT_S))
    {
        bagCursor_ = (bagCursor_ + 1) % slotNum;
    }

    isStickUpOld = isStickUpNow;
    isStickDownOld = isStickDownNow;

    // 使う
    if (IsPickUp || ins.IsTrgDown(KEY_INPUT_RETURN) || IsScene)
    {
        UseBagItem(player, bagCursor_);
    }
}

void ItemManager::UseBagItem(std::shared_ptr<Player> player, int slotIndex)
{
    if (!player) return;

    const auto& slots = bag_.GetSlots();
    if (slotIndex < 0 || slotIndex >= static_cast<int>(slots.size())) return;

    // 武器（装備品）は、使うのではなく装備する
    const ItemParam param = ItemDataTable::GetParam(ItemBase::TypeToName(slots[slotIndex].type));
    if (!param.weapon.empty())
    {
        EquipFromBag(player, slotIndex, param);
        return;
    }

    // 効果を発動するために、その種類のアイテムを一時的に生成する（モデルは読み込まない）
    auto item = CreateItem(slots[slotIndex].type,
        VGet(0.0f, 0.0f, 0.0f), VGet(1.0f, 1.0f, 1.0f), VGet(0.0f, 0.0f, 0.0f));
    if (!item) return;

    item->OnApplyEffect(player);

    // 1個消費（0個になったら枠ごと消える）
    bag_.RemoveOne(slotIndex);

    // 枠が減った場合に、カーソルが範囲外にならないようにする
    int maxIndex = bag_.GetSlotNum() - 1;
    if (bagCursor_ > maxIndex)
    {
        bagCursor_ = maxIndex > 0 ? maxIndex : 0;
    }
}

void ItemManager::EquipFromBag(std::shared_ptr<Player> player, int slotIndex, const ItemParam& param)
{

    const WEAPON_TYPE newWeapon = NameToWeaponType(param.weapon);
    const WEAPON_TYPE oldWeapon = player->GetMainWeaponType();

    if (newWeapon == oldWeapon)
    {
        ShowBagMessage("すでに装備しています");
        return;
    }

    if (!player->CanChangeWeapon())
    {
        ShowBagMessage("今は装備を変更できません（待機・移動中のみ）");
        return;
    }

    // モデルやアニメーションを切り替える。失敗した場合は、バッグも装備もそのまま
    if (!player->ChangeMainWeapon(newWeapon))
    {
        ShowBagMessage("装備できませんでした");
        return;
    }

    // 装備した武器をバッグから1つ減らし、外した武器をバッグへ入れる
    // （先に減らすので、枠が1つ空き、外した武器は必ず入る）
    bag_.RemoveOne(slotIndex);

    std::string oldItemName;
    ItemBase::TYPE oldType;
    if (ItemDataTable::FindItemNameByWeapon(WeaponTypeToName(oldWeapon), oldItemName) &&
        ItemBase::NameToType(oldItemName, oldType))
    {
        bag_.Add(oldType);
    }

    // 枠が変わった場合に、カーソルが範囲外にならないようにする
    int maxIndex = bag_.GetSlotNum() - 1;
    if (bagCursor_ > maxIndex)
    {
        bagCursor_ = maxIndex > 0 ? maxIndex : 0;
    }

    RefreshEquippedLabel(player);
    ShowBagMessage(param.name + "を装備した");

}

void ItemManager::ShowBagMessage(const std::string& message)
{
    bagMessage_ = message;
    bagMessageTimer_ = BAG_MESSAGE_TIME;
}

void ItemManager::RefreshEquippedLabel(const std::shared_ptr<Player>& player)
{

    equippedWeaponLabel_.clear();

    if (!player)
    {
        return;
    }

    // 装備中の武器に対応するアイテムの表示名（item_param.csv の name）を使う。無ければ武器の種類名
    const std::string weaponName = WeaponTypeToName(player->GetMainWeaponType());

    std::string itemName;
    if (ItemDataTable::FindItemNameByWeapon(weaponName, itemName))
    {
        equippedWeaponLabel_ = ItemDataTable::GetParam(itemName).name;
    }
    else
    {
        equippedWeaponLabel_ = weaponName;
    }

}

void ItemManager::DrawBag(void) const
{
    if (!isBagOpen_) return;

    int sx, sy;
    GetDrawScreenSize(&sx, &sy);

    const int prevFontSize = GetFontSize();

    // 背景を暗くする
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, 150);
    DrawBox(0, 0, sx, sy, GetColor(0, 0, 0), TRUE);

    // パネル
    const int px = (sx - BAG_PANEL_W) / 2;
    const int py = (sy - BAG_PANEL_H) / 2;
    SetDrawBlendMode(DX_BLENDMODE_ALPHA, 235);
    DrawBox(px, py, px + BAG_PANEL_W, py + BAG_PANEL_H, GetColor(30, 30, 45), TRUE);
    SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
    DrawBox(px, py, px + BAG_PANEL_W, py + BAG_PANEL_H, GetColor(200, 200, 220), FALSE);

    // タイトル
    SetFontSize(BAG_TITLE_FONT_SIZE);
    DrawFormatString(px + BAG_ROW_MARGIN, py + 16, GetColor(255, 255, 255),
        "バッグ  %d / %d", bag_.GetSlotNum(), ItemBag::SLOT_MAX);

    // 装備中の武器（タイトルの右側）
    if (!equippedWeaponLabel_.empty())
    {
        char equipText[96];
        std::snprintf(equipText, sizeof(equipText), "E: %s", equippedWeaponLabel_.c_str());

        SetFontSize(BAG_TEXT_FONT_SIZE);
        int equipW = GetDrawStringWidth(equipText, static_cast<int>(std::strlen(equipText)));
        DrawStringToHandle(px + BAG_PANEL_W - BAG_ROW_MARGIN - equipW, py + 22, equipText,
            GetColor(255, 220, 80), fontHandle_);
    }

    // 一時メッセージ（装備した・装備できない など）
    if (!bagMessage_.empty())
    {
        SetFontSize(BAG_HINT_FONT_SIZE);
        DrawStringToHandle(px + BAG_ROW_MARGIN, py + 48, bagMessage_.c_str(), GetColor(255, 200, 120),fontHandle_);
    }

    // アイテム一覧
    SetFontSize(BAG_TEXT_FONT_SIZE);
    const int listTop = py + 70;
    const auto& slots = bag_.GetSlots();

    if (slots.empty())
    {
        DrawStringToHandle(px + BAG_ROW_MARGIN, listTop + 8, "アイテムを持っていません",
            GetColor(180, 180, 180),fontHandle_);
    }

    for (int i = 0; i < static_cast<int>(slots.size()); i++)
    {
        const int rowY = listTop + i * BAG_ROW_H;
        const int textY = rowY + (BAG_ROW_H - BAG_TEXT_FONT_SIZE) / 2;
        const bool isSelected = (i == bagCursor_);

        // 選択中の行を強調
        if (isSelected)
        {
            SetDrawBlendMode(DX_BLENDMODE_ALPHA, 90);
            DrawBox(px + 8, rowY, px + BAG_PANEL_W - 8, rowY + BAG_ROW_H - 2,
                GetColor(255, 220, 80), TRUE);
            SetDrawBlendMode(DX_BLENDMODE_NOBLEND, 0);
            DrawStringToHandle(px + 12, textY, ">", GetColor(255, 220, 80),fontHandle_);
        }

        unsigned int color = isSelected ? GetColor(255, 255, 255) : GetColor(200, 200, 200);

        // 名前
        const ItemParam info = ItemDataTable::GetParam(ItemBase::TypeToName(slots[i].type));
        DrawStringToHandle(px + BAG_ROW_MARGIN + 12, textY, info.name.c_str(), color,fontHandle_);

        // 個数（右寄せ）
        char countText[16];
        if (info.weapon.empty())
        {
            std::snprintf(countText, sizeof(countText), "x %d", slots[i].count);
        }
        else
        {
            std::snprintf(countText, sizeof(countText), "[装備]");
        }
        int countW = GetDrawStringWidth(countText, static_cast<int>(std::strlen(countText)));
        DrawStringToHandle(px + BAG_PANEL_W - BAG_ROW_MARGIN - countW, textY, countText, color,fontHandle_);
    }

    // 選択中のアイテムの説明
    if (!slots.empty() && bagCursor_ >= 0 && bagCursor_ < static_cast<int>(slots.size()))
    {
        const int descY = py + BAG_PANEL_H - 78;
        DrawLine(px + 8, descY - 8, px + BAG_PANEL_W - 8, descY - 8, GetColor(120, 120, 140));
        const ItemParam info = ItemDataTable::GetParam(
            ItemBase::TypeToName(slots[bagCursor_].type));
        DrawStringToHandle(px + BAG_ROW_MARGIN, descY, info.description.c_str(),
            GetColor(220, 220, 220),fontHandle_);
    }

    // 操作説明
    SetFontSize(BAG_HINT_FONT_SIZE);

    if (GetJoypadNum() == 0)
    {
        DrawStringToHandle(px + BAG_ROW_MARGIN, py + BAG_PANEL_H - 34,
            "W/S:選択   F/Space:使う   B/ESC:閉じる", GetColor(160, 160, 180),fontHandle_);
    }
    else
    {
        DrawStringToHandle(px + BAG_ROW_MARGIN, py + BAG_PANEL_H - 34,
            "上下:選択   B/X:使う   START:閉じる", GetColor(160, 160, 180),fontHandle_);
    }

    SetFontSize(prevFontSize);
}

void ItemManager::DrawInRange(const VECTOR& center, float range) const
{
    const float rangeSq = range * range;
    for (const auto& item : items_)
    {
        if (!item || !item->IsCollected()) continue; // 取得済み・非表示判定は実装に合わせて調整

        VECTOR diff = VSub(item->GetTransform().pos, center);
        if (VDot(diff, diff) <= rangeSq)
        {
            item->Draw();
        }
    }
}

bool ItemManager::HasItemInRange(const VECTOR& center, float range) const
{
    const float rangeSq = range * range;
    for (const auto& item : items_)
    {
        if (!item || !item->IsCollected()) continue;

        VECTOR diff = VSub(item->GetTransform().pos, center);
        if (VDot(diff, diff) <= rangeSq)
        {
            return true;
        }
    }
    return false;
}