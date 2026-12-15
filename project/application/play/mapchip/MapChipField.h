#pragma once
#include<vector>
#include<string>

#include "Struct.h"
#include"../logic/Data.h"

enum class MapChipType {
	kBlank, // 空白
	kBlock, // ブロック
	kGoal,  // ゴール
};

struct MapChipData {
	std::vector<std::vector<MapChipType>> data;
};

struct EnemySpawnData {
	std::string type;
	float x;
	float y;
};

// ステージに置くバフアイテム (type は BuffTypeFromString で変換する)
struct ItemSpawnData {
	std::string type;
	float x;
	float y;
};

struct StageHighlightData {
	std::string name;
	Bonjin::Vector3 startWorldPos = { 0.0f, 0.0f, 0.0f };
	Bonjin::Vector3 panDirection = { 0.0f, 0.0f, 0.0f };
	float displayDuration = 2.0f;
};

/// <summary>
/// フィールドごとのカメラ設定 (objects.json の "camera")
///   "camera": { "mode": "fixed", "x": 13.5, "y": 7.0, "radius": 60.0 }
///   x, y (マップチップ座標) を省くとフィールドの中央、radius を省くとフィールド全体が画面に収まる距離
/// </summary>
struct FieldCameraData {
	bool isFixed = false;           // false ならふだんどおりプレイヤーを追う
	bool hasTarget = false;         // x, y が書かれていたか
	Bonjin::Vector2 target = { 0.0f, 0.0f }; // 注視点 (マップチップ座標)
	float radius = 0.0f;            // 0 以下なら自動 (画面に収まる距離)
};

/// <summary>
/// 見た目だけの飾りブロックの層 (当たり判定なし。室内の壁などに使う)
/// </summary>
struct DecorationLayerData {
	std::string texture = "resources/textures/block_metal.png";
	float z = 2.0f;                               // 奥(+Z)へずらす量
	float scale = 1.0f;                           // ブロックの大きさの倍率
	Bonjin::Vector4 color = { 1.0f, 1.0f, 1.0f, 1.0f };   // 色 (暗くすると奥にある感じが出る)
	int padding = 0;                              // マップの外側へ広げるマス数 (cells の[0][0]はマップの(-padding,-padding))
	std::vector<std::vector<bool>> cells;         // [行][列] ブロックを置くマス
};

class MapChipField {
public:
	// 1マスの大きさ (飾りブロックをマップの外側に置くときにも使う)
	static inline const float kBlockWidth = 2.0f;
	static inline const float kBlockHeight = 2.0f;

private:
	uint32_t numBlockVertical_ = 0;
	uint32_t numBlockHorizontal_ = 0;

	MapChipData mapChipData_;
	std::vector<EnemySpawnData> enemySpawns_;
	std::vector<ItemSpawnData> itemSpawns_;
	Bonjin::Vector2 playerSpawn_ = { 2.0f, 1.0f };
	std::vector<StageHighlightData> highlights_;
	std::vector<DecorationLayerData> decorations_;
	FieldCameraData camera_;
	std::string fieldType_ = "normal"; // "normal" / "boss"

	bool hasGoal_ = false;
	Bonjin::Vector3 goalPosition_ = { 0.0f, 0.0f, 0.0f };

	// マップチップを読み終えた後の共通処理 (行の長さ揃え・ゴール位置の計算)
	void FinalizeMapChipData();

	// JSONからマップ上に置くもの (player_spawn / enemies / items / highlights / decorations) を読む
	// 位置計算にマップサイズを使うので、マップチップを読んだ後に呼ぶこと
	bool LoadObjectsJson(const std::string& filePath);

public:
	/// <summary>
	/// データリセット
	/// </summary>
	void ResetMapChipData();

	/// <summary>
	/// ステージを読み込む
	/// .json → 1ファイル形式 / .csv → マップチップのみ / 拡張子なし → ステージフォルダ
	/// </summary>
	/// <param name="filePath">ステージファイル または ステージフォルダのパス</param>
	void LoadStage(const std::string& filePath);

	/// <summary>
	/// ステージを構成するフィールドのパスを順番に並べて返す
	/// ステージフォルダの中に field1, field2, ... (フォルダ または .json) があればそれを順に、
	/// 無ければステージ自体を1つのフィールドとして返す
	/// </summary>
	/// <param name="stagePath">ステージファイル または ステージフォルダのパス</param>
	/// <returns>LoadStage に渡せるフィールドのパス (1つ以上)</returns>
	static std::vector<std::string> ListFieldPaths(const std::string& stagePath);

	/// <summary>
	/// ステージフォルダから読み込む (stage.csv: マップの形 / objects.json: プレイヤー・敵・ハイライト・飾り)
	/// </summary>
	/// <param name="folderPath">例: "resources/maps/stage1"</param>
	/// <returns>読み込み成功可否</returns>
	bool LoadFromFolder(const std::string& folderPath);

	/// <summary>
	/// CSVファイルからマップチップだけを読み込む
	/// </summary>
	/// <param name="filePath"></param>
	void LoadmapChipCsv(const std::string& filePath);

	/// <summary>
	/// JSONファイルからステージデータ（マップ・敵・ハイライト）を読み込む
	/// </summary>
	/// <param name="filePath"></param>
	/// <returns>読み込み成功可否</returns>
	bool LoadFromJson(const std::string& filePath);

	//セッター

	//ゲッター
	MapChipType GetMapChipTypeByIndex(uint32_t xIndex, uint32_t yIndex) const;
	Bonjin::Vector3 GetMapChipPosition(float x, float y) const;
	Bonjin::Vector3 GetMapChipPositionByIndex(uint32_t xIndex, uint32_t yIndex) const;
	uint32_t GetNumBlockVirtical() const { return numBlockVertical_; };
	uint32_t GetNumBlockHorizontal() const { return numBlockHorizontal_; };
	IndexSet GetMapChipIndexSetByPosition(const Bonjin::Vector3& position) const;
	Rect GetRectByIndex(uint32_t xIndex, uint32_t yIndex) const;
	IndexSet GetMapChipIndexSetByCenter() const;

	const std::vector<EnemySpawnData>& GetEnemySpawns() const { return enemySpawns_; }
	const std::vector<ItemSpawnData>& GetItemSpawns() const { return itemSpawns_; }
	const std::vector<StageHighlightData>& GetHighlights() const { return highlights_; }
	const std::vector<DecorationLayerData>& GetDecorations() const { return decorations_; }
	const Bonjin::Vector2& GetPlayerSpawn() const { return playerSpawn_; }
	const FieldCameraData& GetCameraData() const { return camera_; }
	const std::string& GetFieldType() const { return fieldType_; }
	bool IsBossField() const { return fieldType_ == "boss"; }
	// フィールド全体の中心 (ワールド座標)
	Bonjin::Vector3 GetFieldCenterPosition() const;
	// フィールド全体の大きさ (ワールド単位。端のブロックの外側まで)
	float GetFieldWidth() const { return kBlockWidth * static_cast<float>(numBlockHorizontal_); }
	float GetFieldHeight() const { return kBlockHeight * static_cast<float>(numBlockVertical_); }
	bool HasGoal() const { return hasGoal_; }
	const Bonjin::Vector3& GetGoalPosition() const { return goalPosition_; }
};
