#include "MapChipField.h"

#include <map>
#include <fstream>
#include <sstream>
#include <cassert>
#include <algorithm> // std::max用
#include <cctype>    // std::tolower用
#include <filesystem>

#include "../../../../externals/nlohmann/json.hpp"

using namespace Bonjin;

namespace {
    std::map<std::string, MapChipType> mapChipTable = {
        {"0", MapChipType::kBlank},
        {"1", MapChipType::kBlock},
        {"2", MapChipType::kGoal},
        {"G", MapChipType::kGoal},
        {"g", MapChipType::kGoal},
    };
}

void MapChipField::ResetMapChipData() {
    mapChipData_.data.clear();
    enemySpawns_.clear();
    itemSpawns_.clear();
    highlights_.clear();
    decorations_.clear();
    camera_ = {};
    fieldType_ = "normal";
    playerSpawn_ = { 2.0f, 1.0f };
    hasGoal_ = false;
    goalPosition_ = { 0.0f, 0.0f, 0.0f };
    numBlockVertical_ = 0;
    numBlockHorizontal_ = 0;
}

namespace {
    // 末尾が suffix で終わるか (大文字小文字は区別しない)
    bool EndsWith(const std::string& str, const std::string& suffix) {
        if (str.length() < suffix.length()) {
            return false;
        }
        return std::equal(suffix.rbegin(), suffix.rend(), str.rbegin(),
            [](char a, char b) { return std::tolower(static_cast<unsigned char>(a)) == std::tolower(static_cast<unsigned char>(b)); });
    }
}

void MapChipField::LoadStage(const std::string& filePath) {
    // 拡張子判定
    if (EndsWith(filePath, ".json")) {
        if (!LoadFromJson(filePath)) {
            // JSON読み込み失敗時はアサートまたはログ
            assert(false && "Failed to load stage json");
        }
    } else if (EndsWith(filePath, ".csv")) {
        LoadmapChipCsv(filePath);
    } else {
        // 拡張子なし = ステージフォルダ (stage.csv + objects.json)
        if (!LoadFromFolder(filePath)) {
            assert(false && "Failed to load stage folder");
        }
    }
}

std::vector<std::string> MapChipField::ListFieldPaths(const std::string& stagePath) {
    // ファイル指定 (.json / .csv) はそれ自体が1つのフィールド
    if (EndsWith(stagePath, ".json") || EndsWith(stagePath, ".csv")) {
        return { stagePath };
    }

    std::string dir = stagePath;
    if (!dir.empty() && dir.back() != '/' && dir.back() != '\\') {
        dir += '/';
    }

    // field1, field2, ... を番号が途切れるまで探す
    //   fieldN/ (stage.csv + objects.json) または fieldN.json
    std::vector<std::string> fieldPaths;
    for (int number = 1;; ++number) {
        const std::string fieldName = dir + "field" + std::to_string(number);
        if (std::filesystem::exists(fieldName + "/stage.csv")) {
            fieldPaths.push_back(fieldName);
        } else if (std::filesystem::exists(fieldName + ".json")) {
            fieldPaths.push_back(fieldName + ".json");
        } else {
            break;
        }
    }

    // フィールド分けしていないステージ (stage.csv + objects.json が直下にある) は1フィールド
    if (fieldPaths.empty()) {
        fieldPaths.push_back(stagePath);
    }
    return fieldPaths;
}

bool MapChipField::LoadFromFolder(const std::string& folderPath) {
    std::string dir = folderPath;
    if (!dir.empty() && dir.back() != '/' && dir.back() != '\\') {
        dir += '/';
    }

    // 1. マップの形 (オブジェクトの位置計算にマップサイズが要るので先に読む)
    LoadmapChipCsv(dir + "stage.csv");

    // 2. マップ上に置くもの
    return LoadObjectsJson(dir + "objects.json");
}

bool MapChipField::LoadFromJson(const std::string& filePath) {
    ResetMapChipData();

    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    nlohmann::json root;
    try {
        file >> root;
    } catch (const std::exception&) {
        file.close();
        return false;
    }
    file.close();

    // マップ構造
    if (root.contains("map") && root["map"].is_array()) {
        const auto& mapArray = root["map"];
        for (uint32_t rowIndex = 0; rowIndex < mapArray.size(); ++rowIndex) {
            std::vector<MapChipType> mapChipLine;

            if (mapArray[rowIndex].is_string()) {
                // 文字列配列の場合（例: "1000000001"）
                const std::string lineStr = mapArray[rowIndex].get<std::string>();
                for (uint32_t colIndex = 0; colIndex < lineStr.length(); ++colIndex) {
                    char c = lineStr[colIndex];
                    if (c == '1') {
                        mapChipLine.push_back(MapChipType::kBlock);
                    } else if (c == '2' || c == 'G' || c == 'g') {
                        mapChipLine.push_back(MapChipType::kGoal);
                        hasGoal_ = true;
                    } else if (c == 'P' || c == 'p') {
                        mapChipLine.push_back(MapChipType::kBlank);
                        playerSpawn_ = { static_cast<float>(colIndex), static_cast<float>(rowIndex) };
                    } else {
                        mapChipLine.push_back(MapChipType::kBlank);
                    }
                }
            } else if (mapArray[rowIndex].is_array()) {
                // 数値配列の場合（例: [1, 0, 0, 1]）
                for (uint32_t colIndex = 0; colIndex < mapArray[rowIndex].size(); ++colIndex) {
                    int val = mapArray[rowIndex][colIndex].get<int>();
                    if (val == 1) {
                        mapChipLine.push_back(MapChipType::kBlock);
                    } else if (val == 2) {
                        mapChipLine.push_back(MapChipType::kGoal);
                        hasGoal_ = true;
                    } else {
                        mapChipLine.push_back(MapChipType::kBlank);
                    }
                }
            }

            numBlockHorizontal_ = std::max(numBlockHorizontal_, static_cast<uint32_t>(mapChipLine.size()));
            mapChipData_.data.push_back(mapChipLine);
        }
    }

    FinalizeMapChipData();

    // マップ上に置くもの (プレイヤー・敵・ハイライト・飾り)
    return LoadObjectsJson(filePath);
}

void MapChipField::FinalizeMapChipData() {
    numBlockVertical_ = static_cast<uint32_t>(mapChipData_.data.size());

    // 各行の長さがバラバラだとバグの原因になるため、一番長い行に合わせて空白で埋める
    for (auto& line : mapChipData_.data) {
        if (line.size() < numBlockHorizontal_) {
            line.resize(numBlockHorizontal_, MapChipType::kBlank);
        }
    }

    // ゴール座標の計算
    if (hasGoal_) {
        for (uint32_t y = 0; y < numBlockVertical_; ++y) {
            for (uint32_t x = 0; x < numBlockHorizontal_; ++x) {
                if (mapChipData_.data[y][x] == MapChipType::kGoal) {
                    goalPosition_ = GetMapChipPositionByIndex(x, y);
                    break;
                }
            }
        }
    }
}

bool MapChipField::LoadObjectsJson(const std::string& filePath) {
    std::ifstream file(filePath);
    if (!file.is_open()) {
        return false;
    }

    nlohmann::json root;
    try {
        file >> root;
    } catch (const std::exception&) {
        return false;
    }

    // 1. プレイヤースポーン位置
    if (root.contains("player_spawn") && root["player_spawn"].is_object()) {
        playerSpawn_.x = root["player_spawn"].value("x", playerSpawn_.x);
        playerSpawn_.y = root["player_spawn"].value("y", playerSpawn_.y);
    }

    // 1.5 フィールドの種類とカメラ設定
    fieldType_ = root.value("fieldType", fieldType_);
    if (root.contains("camera") && root["camera"].is_object()) {
        const auto& cam = root["camera"];
        camera_.isFixed = cam.value("mode", std::string("follow")) == "fixed";
        camera_.hasTarget = cam.contains("x") && cam.contains("y");
        camera_.target.x = cam.value("x", 0.0f);
        camera_.target.y = cam.value("y", 0.0f);
        camera_.radius = cam.value("radius", 0.0f);
    }

    // 2. 敵の配置
    if (root.contains("enemies") && root["enemies"].is_array()) {
        for (const auto& item : root["enemies"]) {
            std::string type = item.value("type", "normalenemy");
            float x = item.value("x", 0.0f);
            float y = item.value("y", 0.0f);
            enemySpawns_.push_back({ type, x, y });
        }
    }

    // 2.5 バフアイテムの配置 (type: speedup / recharge / maxhp)
    if (root.contains("items") && root["items"].is_array()) {
        for (const auto& item : root["items"]) {
            std::string type = item.value("type", "speedup");
            float x = item.value("x", 0.0f);
            float y = item.value("y", 0.0f);
            itemSpawns_.push_back({ type, x, y });
        }
    }

    // 3. ハイライト演出データ
    if (root.contains("highlights") && root["highlights"].is_array()) {
        for (const auto& item : root["highlights"]) {
            StageHighlightData hl;
            hl.name = item.value("name", "Highlight");
            std::string type = item.value("type", "index");
            hl.displayDuration = item.value("duration", item.value("displayDuration", 2.0f));

            if (item.contains("panDirection") && item["panDirection"].is_object()) {
                hl.panDirection.x = item["panDirection"].value("x", 0.0f);
                hl.panDirection.y = item["panDirection"].value("y", 0.0f);
                hl.panDirection.z = item["panDirection"].value("z", 0.0f);
            } else {
                hl.panDirection.x = item.value("panDirectionX", 0.0f);
                hl.panDirection.y = item.value("panDirectionY", 0.0f);
                hl.panDirection.z = item.value("panDirectionZ", 0.0f);
            }

            if (type == "goal") {
                if (hasGoal_) {
                    hl.startWorldPos = goalPosition_;
                } else {
                    hl.startWorldPos = GetMapChipPosition(static_cast<float>(numBlockHorizontal_ - 3), 1.0f);
                }
            } else if (type == "enemy") {
                size_t enemyIdx = item.value("enemyIndex", 0);
                if (enemyIdx < enemySpawns_.size()) {
                    hl.startWorldPos = GetMapChipPosition(enemySpawns_[enemyIdx].x, enemySpawns_[enemyIdx].y);
                } else if (!enemySpawns_.empty()) {
                    hl.startWorldPos = GetMapChipPosition(enemySpawns_[0].x, enemySpawns_[0].y);
                } else {
                    hl.startWorldPos = GetMapChipPosition(static_cast<float>(numBlockHorizontal_ / 2), static_cast<float>(numBlockVertical_ / 2));
                }
            } else if (type == "world") {
                hl.startWorldPos.x = item.value("startX", 0.0f);
                hl.startWorldPos.y = item.value("startY", 0.0f);
                hl.startWorldPos.z = item.value("startZ", 0.0f);
            } else { // "index" (マップチップ座標)
                float sx = item.value("startX", 0.0f);
                float sy = item.value("startY", 0.0f);
                hl.startWorldPos = GetMapChipPosition(sx, sy);
            }

            highlights_.push_back(hl);
        }
    }

    // ハイライトが未定義でゴールがある場合は自動でゴールをハイライト
    if (highlights_.empty() && hasGoal_) {
        StageHighlightData hl;
        hl.name = "Goal";
        hl.startWorldPos = goalPosition_;
        hl.panDirection = { 0.0f, 1.5f, 0.0f };
        hl.displayDuration = 2.5f;
        highlights_.push_back(hl);
    }

    // 4. 見た目だけの飾りブロック (当たり判定なし)
    //   "decorations": [ { "texture": "...", "z": 2.0, "scale": 1.0, "color": [r,g,b,a],
    //                      "fill": true か "map": ["0110", ...] (1 の所に置く) } ]
    if (root.contains("decorations") && root["decorations"].is_array()) {
        for (const auto& item : root["decorations"]) {
            DecorationLayerData layer;
            layer.texture = item.value("texture", layer.texture);
            layer.z = item.value("z", layer.z);
            layer.scale = item.value("scale", layer.scale);
            if (item.contains("color") && item["color"].is_array() && item["color"].size() >= 3) {
                const auto& c = item["color"];
                layer.color = { c[0].get<float>(), c[1].get<float>(), c[2].get<float>(),
                                c.size() >= 4 ? c[3].get<float>() : 1.0f };
            }

            // "padding": マップの外側へ何マス広げて埋めるか (fill / outside のとき)
            const int padding = (std::max)(0, item.value("padding", 0));
            const int rows = static_cast<int>(numBlockVertical_) + padding * 2;
            const int cols = static_cast<int>(numBlockHorizontal_) + padding * 2;

            if (item.value("fill", false)) {
                // マップ全体 (+外側) を埋める (奥の壁を一面に貼るとき用)
                layer.padding = padding;
                layer.cells.assign(rows, std::vector<bool>(cols, true));
            } else if (item.value("outside", false)) {
                // マップの外側だけを埋める (ステージの周りを囲むとき用)
                layer.padding = padding;
                layer.cells.assign(rows, std::vector<bool>(cols, false));
                for (int y = 0; y < rows; ++y) {
                    for (int x = 0; x < cols; ++x) {
                        const bool inside = y >= padding && y < padding + static_cast<int>(numBlockVertical_) &&
                                            x >= padding && x < padding + static_cast<int>(numBlockHorizontal_);
                        layer.cells[y][x] = !inside;
                    }
                }
            } else if (item.contains("map") && item["map"].is_array()) {
                for (const auto& row : item["map"]) {
                    std::vector<bool> line;
                    if (row.is_string()) {
                        for (char c : row.get<std::string>()) {
                            line.push_back(c == '1');
                        }
                    }
                    layer.cells.push_back(std::move(line));
                }
            }
            decorations_.push_back(std::move(layer));
        }
    }

    return true;
}

void MapChipField::LoadmapChipCsv(const std::string& filePath) {
    ResetMapChipData();

    std::ifstream file(filePath);
    assert(file.is_open());

    // マップチップだけを読む (敵などは objects.json 側)
    std::string line;
    while (getline(file, line)) {
        // 改行コード(\r)が末尾に残る場合への対策（Windows環境などの安全策）
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty()) {
            continue;
        }

        std::vector<MapChipType> mapChipLine;
        std::istringstream lineStream(line);
        std::string word;

        // カンマ区切りで各ブロックを読み込む
        while (getline(lineStream, word, ',')) {
            // 前後の空白を除去
            word.erase(std::remove_if(word.begin(), word.end(), ::isspace), word.end());

            auto it = mapChipTable.find(word);
            const MapChipType chipType = (it != mapChipTable.end()) ? it->second : MapChipType::kBlank;
            mapChipLine.push_back(chipType);
            if (chipType == MapChipType::kGoal) {
                hasGoal_ = true;
            }
        }

        numBlockHorizontal_ = std::max(numBlockHorizontal_, static_cast<uint32_t>(mapChipLine.size()));
        mapChipData_.data.push_back(mapChipLine);
    }

    FinalizeMapChipData();
}

MapChipType MapChipField::GetMapChipTypeByIndex(uint32_t xIndex, uint32_t yIndex) const {
    // メンバ変数に変更した numBlockHorizontal_ と numBlockVertical_ で範囲チェック
    if (xIndex >= numBlockHorizontal_ || yIndex >= numBlockVertical_) {
        return MapChipType::kBlank;
    }

    return mapChipData_.data[yIndex][xIndex];
}

Vector3 MapChipField::GetMapChipPosition(float x, float y) const {
    return Vector3(kBlockWidth * x, kBlockHeight * (static_cast<float>(numBlockVertical_) - 1.0f - y), 0.0f);
}

Vector3 MapChipField::GetFieldCenterPosition() const {
    // 端のマスの中心どうしの真ん中 = フィールド全体の中心
    return GetMapChipPosition((static_cast<float>(numBlockHorizontal_) - 1.0f) * 0.5f,
                              (static_cast<float>(numBlockVertical_) - 1.0f) * 0.5f);
}

Vector3 MapChipField::GetMapChipPositionByIndex(uint32_t xIndex, uint32_t yIndex) const {
    return GetMapChipPosition(static_cast<float>(xIndex), static_cast<float>(yIndex));
}

IndexSet MapChipField::GetMapChipIndexSetByPosition(const Vector3& position) const {
    IndexSet indexSet = {};
    indexSet.xIndex = uint32_t((position.x + kBlockWidth / 2.0f) / kBlockWidth);
    // メンバ変数 numBlockVertical_ を使用
    indexSet.yIndex = uint32_t(numBlockVertical_ - ((position.y + kBlockHeight / 2.0f) / kBlockHeight));
    return indexSet;
}

Rect MapChipField::GetRectByIndex(uint32_t xIndex, uint32_t yIndex) const {
    Vector3 center = GetMapChipPositionByIndex(xIndex, yIndex);

    Rect rect;
    rect.left = center.x + kBlockWidth / 2.0f;
    rect.right = center.x - kBlockWidth / 2.0f;
    rect.top = center.y + kBlockHeight / 2.0f;
    rect.bottom = center.y - kBlockHeight / 2.0f;

    return rect;
}

IndexSet MapChipField::GetMapChipIndexSetByCenter() const {
    IndexSet centerIndex = {};

    // 横幅（列数）の半分を中心とする
    centerIndex.xIndex = numBlockHorizontal_ / 2;

    // 縦幅（行数）の半分を中心とする
    centerIndex.yIndex = numBlockVertical_ / 2;

    return centerIndex;
}
