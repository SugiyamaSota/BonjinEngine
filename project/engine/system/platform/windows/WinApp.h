#pragma once
#include<Windows.h>
#include<stdint.h>
#include<filesystem>
#include<memory>

namespace Bonjin {

class WinApp {
public:
	// クライアント領域（ゲーム画面）の大きさ
	static constexpr int32_t kClientWidth = 1280;
	static constexpr int32_t kClientHeight = 720;
	// 画面の中心座標
	static constexpr float kClientCenterX = kClientWidth * 0.5f;
	static constexpr float kClientCenterY = kClientHeight * 0.5f;

private:
	// GetInstance() の中でしか作れないようにするための鍵
	struct ConstructorKey { explicit ConstructorKey() = default; };

public:
	// make_unique で生成するためのコンストラクタ（鍵がないと呼べない）
	explicit WinApp(ConstructorKey);

public:
	/// --- インスタンス関連 ---
	/// <summary>
	/// インスタンスを生成
	/// </summary>
	static WinApp* GetInstance();

	/// <summary>
	/// インスタンスを破棄
	/// </summary>
	static void DestroyInstance();

	/// <summary>
	/// コピーコンストラクタを削除
	/// </summary>
	/// <param name=""></param>
	WinApp(const WinApp&) = delete;

	/// <summary>
	/// コピー演算子を削除
	/// </summary>
	WinApp& operator=(const WinApp&) = delete;

	/// --- 汎用関数 ---
	/// <summary>
	/// デストラクタ
	/// </summary>
	~WinApp();

	/// <summary>
	/// ウィンドウ管理
	/// </summary>
	/// <returns>ウィンドウの有無</returns>
	bool ProcessMessage();

	/// --- 取得関数 ---
	/// <summary>
	/// クライアント領域の幅を取得
	/// </summary>
	/// <returns>画面の幅</returns>
	int32_t GetClientWidth() { return kClientWidth; }

	/// <summary>
	/// クライアント領域の高さを取得
	/// </summary>
	/// <returns>画面の高さ</returns>
	int32_t GetClientHeight() { return kClientHeight; }

	/// <summary>
	/// ウィンドウハンドルを取得
	/// </summary>
	/// <returns>ウィンドウハンドル</returns>
	HWND GetHWND() { return hwnd_; }

	/// <summary>
	/// インスタンスハンドルを取得
	/// </summary>
	/// <returns>インスタンスハンドル</returns>
	HINSTANCE GetHInstance() { return hInstance_; }

private:
	/// --- 変数 --- 
	// シングルトンインスタンス
	static std::unique_ptr<WinApp> instance_;

	// ウィンドウハンドル
	HWND hwnd_ = nullptr;

	// インスタンスハンドル
	HINSTANCE hInstance_ = nullptr;

	/// --- 関数 ---
	/// <summary>
	/// 初期化処理
	/// </summary>
	void Initialize();

	/// <summary>
	/// ウィンドウプロシージャ
	/// </summary>
	static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wparam, LPARAM lparam);

	/// <summary>
	/// ダンプの設定
	/// </summary>
	static LONG WINAPI ExportDump(EXCEPTION_POINTERS* exception);
};

} // namespace Bonjin
