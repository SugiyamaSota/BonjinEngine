"""
攻撃テレポート用のライダーキック (飛び蹴りの決めポーズ) を作って glTF に書き出す Blender スクリプト

ポーズ (横から見て、右が前):
      頭
  ┐  │── 前の腕 (右腕) をまっすぐ前へ
  └──┤      後ろの腕 (左腕) は後ろへ引いて肘を立てる
     │
  <  └──────  蹴り足 (右足) をまっすぐ前へ
              軸足 (左足) は膝を曲げてたたむ
動きはほぼ無く、素早く構えてそのまま止まる (最後のフレームで静止)。

■ 使い方 (make_double_jump.py と同じ)
  A. Blender で新規ファイル → Scripting タブ → このファイルを開いて「▶ Run Script」
     (シーン内のオブジェクトは全部消えるので必ず新規ファイルで)
  B. & "C:\\Program Files\\Blender Foundation\\Blender 5.1\\blender.exe" --background --python tools/blender/make_teleport_kick.py

■ 出力
  resources/models/player/animation/teleportKick/teleportKick.gltf (+ .bin)

■ 角度の決め方 (TUCK_POSE ではなく KICK_POSE)
  "pitch" = 体の左右軸まわり。+ で「上を向いている部分が前へ倒れる」
            (下向きの脚なら - で前へ上がる。前向きの腕なら + で下がる)
  "yaw"   = 体の上下軸まわり。+ で「左を向いている部分が後ろへ回る」
            (Tポーズの左腕なら + で後ろへ、右腕なら + で前へ)
  リストは左から順に適用する。基準はTポーズ。
"""

import math
import os

import bpy
from mathutils import Quaternion, Vector

# ============================================================
# 設定
# ============================================================

PROJECT_DIR = "C:/dev/BonjinEngine/project"
SOURCE_FBX = os.path.join(PROJECT_DIR, "resources/models/player/animation/jump/Jump.fbx")
OUTPUT_GLTF = os.path.join(PROJECT_DIR, "resources/models/player/animation/teleportKick/teleportKick.gltf")

# Blender の画面で見るとき、メッシュ (体の見た目) を隠して骨だけ表示するか
# 書き出しは骨だけなので、隠してもゲームには影響しない
HIDE_MESH = True

FPS = 30
DURATION = 0.35  # 秒。クリップ全体の長さ (残りは決めポーズで静止)
POSE_IN = 0.1    # 秒。Tポーズ側から決めポーズまで構える時間

KICK_POSE = {
    # 上半身: ほんの少し後ろへ反らす (蹴りの反動)
    "mixamorig:Spine": [("pitch", -5)],
    "mixamorig:Spine1": [("pitch", -5)],
    "mixamorig:Neck": [("pitch", 5)],  # 顔は前を見る

    # 蹴り足 (右): 下向き → 真横 (前) へ。膝は伸ばす
    "mixamorig:RightUpLeg": [("pitch", -90)],
    "mixamorig:RightLeg": [("pitch", 0)],
    "mixamorig:RightFoot": [("pitch", -20)],  # つま先を上げて足裏で蹴る

    # 軸足 (左): 太ももを少し前へ、膝を深く曲げてたたむ
    "mixamorig:LeftUpLeg": [("pitch", -30)],
    "mixamorig:LeftLeg": [("pitch", 110)],

    # 前の腕 (右): Tポーズの横向き → 前へ、少しだけ下げる
    "mixamorig:RightArm": [("yaw", 85), ("pitch", 10)],

    # 後ろの腕 (左): 腕をひねって肘の曲がる向きを上にしてから (pitch)、後ろへ引く (yaw)
    "mixamorig:LeftArm": [("pitch", 90), ("yaw", 60)],
    # 肘を曲げて拳を上に立てる (Tポーズでの肘の曲がる向き = 前 = yaw の -)
    "mixamorig:LeftForeArm": [("yaw", -100)],
}

# ============================================================
# 補助関数 (make_double_jump.py と同じ考え方)
# ============================================================


def smoothstep(edge0, edge1, x):
    if edge1 <= edge0:
        return 1.0 if x >= edge1 else 0.0
    t = max(0.0, min(1.0, (x - edge0) / (edge1 - edge0)))
    return t * t * (3.0 - 2.0 * t)


def body_axes(armature):
    """骨格から体の軸 (アーマチュア空間) を求める。pitch=体の左, yaw=体の上"""
    bones = armature.data.bones
    left = (bones["mixamorig:LeftUpLeg"].head_local - bones["mixamorig:RightUpLeg"].head_local).normalized()
    up = bones["mixamorig:Spine"].head_local - bones["mixamorig:Hips"].head_local
    up = (up - left * up.dot(left)).normalized()
    return {"pitch": left, "yaw": up}


def to_pose_rotation(pose_bone, rotations, axes, weight):
    """体の軸まわりの回転を、ポーズボーンのローカル回転 (q = M^-1 R M) に変換する"""
    rest_inv = pose_bone.bone.matrix_local.to_3x3().normalized().inverted()
    q = Quaternion()
    for axis_name, degrees in rotations:
        local_axis = (rest_inv @ axes[axis_name]).normalized()
        q = Quaternion(local_axis, math.radians(degrees * weight)) @ q
    return q


# ============================================================
# 本体
# ============================================================


def clear_scene():
    for obj in list(bpy.data.objects):
        bpy.data.objects.remove(obj, do_unlink=True)
    for action in list(bpy.data.actions):
        bpy.data.actions.remove(action)


def show_bones_only(armature):
    """骨を棒で表示し、メッシュより手前に描く。HIDE_MESH ならメッシュは隠す"""
    armature.show_in_front = True
    armature.data.display_type = "STICK"
    if HIDE_MESH:
        for obj in bpy.context.scene.objects:
            if obj.type == "MESH":
                obj.hide_set(True)


def import_armature():
    bpy.ops.import_scene.fbx(filepath=SOURCE_FBX)
    armature = next(o for o in bpy.context.scene.objects if o.type == "ARMATURE")
    show_bones_only(armature)
    armature.animation_data_clear()
    for action in list(bpy.data.actions):
        bpy.data.actions.remove(action)
    for pose_bone in armature.pose.bones:
        pose_bone.rotation_mode = "QUATERNION"
        pose_bone.rotation_quaternion = Quaternion()
        pose_bone.location = Vector()
        pose_bone.scale = Vector((1.0, 1.0, 1.0))
    return armature


def create_animation(armature):
    scene = bpy.context.scene
    scene.render.fps = FPS
    frame_count = max(1, round(DURATION * FPS))
    pose_in_ratio = POSE_IN / DURATION
    scene.frame_start = 0
    scene.frame_end = frame_count

    armature.animation_data_create()
    action = bpy.data.actions.new("TeleportKick")
    armature.animation_data.action = action

    axes = body_axes(armature)
    pose_bones = armature.pose.bones
    previous = {}

    for frame in range(frame_count + 1):
        t = frame / frame_count
        # 0 → 1 で構えきったら、あとは 1 のまま (決めポーズで静止)
        weight = smoothstep(0.0, pose_in_ratio, t)

        for name, rotations in KICK_POSE.items():
            if name not in pose_bones:
                print("[TeleportKick] ボーンが見つからない:", name)
                continue
            q = to_pose_rotation(pose_bones[name], rotations, axes, weight)
            if name in previous:
                q.make_compatible(previous[name])
            previous[name] = q.copy()

            pose_bone = pose_bones[name]
            pose_bone.rotation_quaternion = q
            pose_bone.keyframe_insert("rotation_quaternion", frame=frame)

    # 画面で確認しやすいよう、決めポーズのフレームを表示しておく
    scene.frame_set(frame_count)
    return action


def export_gltf(armature):
    os.makedirs(os.path.dirname(OUTPUT_GLTF), exist_ok=True)
    for obj in bpy.context.scene.objects:
        obj.select_set(obj == armature)
    bpy.context.view_layer.objects.active = armature

    bpy.ops.export_scene.gltf(
        filepath=OUTPUT_GLTF,
        export_format="GLTF_SEPARATE",
        use_selection=True,
        export_animations=True,
    )
    print("[TeleportKick] 書き出し:", OUTPUT_GLTF)


def main():
    clear_scene()
    armature = import_armature()
    create_animation(armature)
    export_gltf(armature)


main()
