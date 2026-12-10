#include "ImGuiManager.h"

#include"BonjinEngine.h"
#include "SrvManager.h"

#ifdef USE_IMGUI
#include "../../externals/imgui/imgui_internal.h"
#endif

namespace Bonjin {

ImGuiManager* ImGuiManager::GetInstance() {
	static ImGuiManager instance;
	return &instance;
}

ImGuiManager::ImGuiManager() {
}

ImGuiManager::~ImGuiManager() {

}

void ImGuiManager::Initialize() {
#ifdef USE_IMGUI
	IMGUI_CHECKVERSION();
	ImGui::CreateContext();
	ImGui::StyleColorsDark();

	// ドッキングの有効化
	ImGuiIO& io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_DockingEnable;

	// 日本語フォントの読み込み（Windowsシステムフォント）
	const char* fontCandidates[] = {
		"C:\\Windows\\Fonts\\meiryo.ttc",
		"C:\\Windows\\Fonts\\msgothic.ttc",
		"C:\\Windows\\Fonts\\YuGothM.ttc"
	};
	for (const char* fontPath : fontCandidates) {
		DWORD attr = GetFileAttributesA(fontPath);
		if (attr != INVALID_FILE_ATTRIBUTES && !(attr & FILE_ATTRIBUTE_DIRECTORY)) {
			ImFontConfig config;
			io.Fonts->AddFontFromFileTTF(fontPath, 18.0f, &config, io.Fonts->GetGlyphRangesJapanese());
			break;
		}
	}

	ImGui_ImplWin32_Init(WinApp::GetInstance()->GetHWND());

	// 1. SrvManagerからImGui用のインデックスを安全に確保
	uint32_t imguiSrvIndex = SrvManager::GetInstance()->Allocate();

	// 2. 確保したインデックスからCPU/GPUハンドルを取得
	D3D12_CPU_DESCRIPTOR_HANDLE cpuHandle = SrvManager::GetInstance()->GetCPUHandle(imguiSrvIndex);
	D3D12_GPU_DESCRIPTOR_HANDLE gpuHandle = SrvManager::GetInstance()->GetGPUHandle(imguiSrvIndex);

	// 3. ImGui_ImplDX12_InitInfo構造体を使用して初期化
	ImGui_ImplDX12_InitInfo initInfo = {};
	initInfo.Device = DirectXCommon::GetInstance()->GetDevice();
	initInfo.CommandQueue = DirectXCommon::GetInstance()->GetCommandQueue();
	initInfo.NumFramesInFlight = 2;
	initInfo.RTVFormat = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
	initInfo.SrvDescriptorHeap = DirectXCommon::GetInstance()->GetSRVDescriptorHeap();
	initInfo.LegacySingleSrvCpuDescriptor = cpuHandle;
	initInfo.LegacySingleSrvGpuDescriptor = gpuHandle;

	ImGui_ImplDX12_Init(&initInfo);
#endif
}
void ImGuiManager::NewFrame() {
#ifdef USE_IMGUI
	ImGui_ImplWin32_NewFrame();
	ImGui_ImplDX12_NewFrame();
	ImGui::NewFrame();

	// 全画面対応のドックスペースをメインビューポートに作成
	ImGuiID dockspace_id = ImGui::DockSpaceOverViewport(0, nullptr, ImGuiDockNodeFlags_PassthruCentralNode);

	static bool firstTime = true;
	if (firstTime) {
		firstTime = false;

		// 既存のレイアウトをクリアして再構築
		ImGui::DockBuilderRemoveNode(dockspace_id);
		ImGui::DockBuilderAddNode(dockspace_id, ImGuiDockNodeFlags_PassthruCentralNode | ImGuiDockNodeFlags_DockSpace);
		ImGui::DockBuilderSetNodeSize(dockspace_id, ImGui::GetMainViewport()->Size);

		// 分割
		ImGuiID dock_id_left;
		ImGuiID dock_id_right;
		ImGui::DockBuilderSplitNode(dockspace_id, ImGuiDir_Left, 0.25f, &dock_id_left, &dock_id_right);

		ImGuiID dock_id_top_right;
		ImGuiID dock_id_bottom_right;
		// 右半分を上下に分割 (下部35%)
		ImGui::DockBuilderSplitNode(dock_id_right, ImGuiDir_Down, 0.35f, &dock_id_bottom_right, &dock_id_top_right);

		// 各ウィンドウをドッキング
		ImGui::DockBuilderDockWindow("System Settings", dock_id_left);
		ImGui::DockBuilderDockWindow("Scene Settings", dock_id_left);
		ImGui::DockBuilderDockWindow("Game View", dock_id_top_right);
		ImGui::DockBuilderDockWindow("Hierarchy", dock_id_bottom_right);

		ImGui::DockBuilderFinish(dockspace_id);
	}
#endif
}

void ImGuiManager::EndFrame() {
#ifdef USE_IMGUI
	ImGui::Render();
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), DirectXCommon::GetInstance()->GetCommandList());
#endif
}

void ImGuiManager::Finalize() {
#ifdef USE_IMGUI
	ImGui_ImplDX12_Shutdown();
	ImGui_ImplWin32_Shutdown();
	ImGui::DestroyContext();
	// シングルトンインスタンスをnullptrに戻す
#endif
}

} // namespace Bonjin
