#pragma once
#include <chrono>
#include <memory>

namespace Bonjin {

    class Time {
    private:
        // GetInstance() の中でしか作れないようにするための鍵
        struct ConstructorKey { explicit ConstructorKey() = default; };

    public:
        // make_unique で生成するためのコンストラクタ（鍵がないと呼べない）
        explicit Time(ConstructorKey) {}
        ~Time() = default;

        // コピー禁止
        Time(const Time&) = delete;
        Time& operator=(const Time&) = delete;

    public:
        // ゲームの想定フレームレート
        static constexpr float kTargetFps = 60.0f;
        // 1 フレームを固定の時間として進めるときの経過時間 (秒)
        static constexpr float kFixedDeltaTime = 1.0f / kTargetFps;

    public:
        // シングルトン: インスタンスの取得
        static Time* GetInstance();
        // シングルトン: インスタンスの破棄
        static void DestroyInstance();

    public:
        // 💡 毎フレームの開始時に呼び出し、次のフレームのデルタタイムを計算するための準備をする
        void Update();

        // 💡 デルタタイムを取得 (秒単位)
        float GetDeltaTime() const { return deltaTime_; }

        // 💡 経過時間 (起動からの合計時間) を取得 (秒単位)
        float GetElapsedTime() const { return elapsedTime_; }

    private:
        static std::unique_ptr<Time> instance_;

        // 💡 デルタタイム (秒)
        float deltaTime_ = 0.0f;
        // 💡 経過時間 (秒)
        float elapsedTime_ = 0.0f;

        // 💡 前のフレームの時刻
        std::chrono::steady_clock::time_point prevTime_;
    };

}