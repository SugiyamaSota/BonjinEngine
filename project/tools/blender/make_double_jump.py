"""
2段ジャンプ (クルっと前方宙返り) のアニメーションを作って glTF に書き出す Blender スクリプト

■ 使い方
  A. Blender の画面で: 新規ファイル → Scripting タブ → このファイルを開いて「▶ Run Script」
     (実行するとシーン内のオブジェクトは全部消えます。必ず新規ファイルで)
     実行後はそのままタイムラインで再生して動きを確認できる。
  B. コマンドラインで (画面を出さずに書き出しだけ):
     & "C:\\Program Files\\Blender Foundation\\Blender 5.1\\blender.exe" --background --python tools/blender/make_double_jump.py

■ 出力
  resources/models/player/animation/doubleJump/doubleJump.gltf (+ .bin)

■ 仕組みの要点
  ・骨格は既存の Jump.fbx (Mixamo) を読み込んで使う。ボーン名 "mixamorig:*" が
    そのまま残るので、エンジンの PlayerAnimator がボーン名で対応付けできる。
  ・回転は「体の軸」(左方向 L・上方向 U) を基準に指定する。
    FBX の読み込み方でワールドの向きが変わっても、骨格から軸を求めるので影響しない。
  ・全フレームにキーを打つ (1フレームごとに角度を計算)。
    クォータニオンで 0° と 360° だけにキーを打つと「同じ姿勢」と見なされて回らないため。
"""

import math
import os

import bpy
from mathutils import Quaternion, Vector

# ============================================================
# 設定 (ここを変えて調整する)
# ============================================================

# プロジェクトのフォルダ (Blender の画面から実行すると __file__ が当てにならないので固定)
PROJECT_DIR = "C:/dev/BonjinEngine/project"
SOURCE_FBX = os.path.join(PROJECT_DIR, "resources/models/player/animation/jump/Jump.fbx")
OUTPUT_GLTF = os.path.join(PROJECT_DIR, "resources/models/player/animation/doubleJump/doubleJump.gltf")

# Blender の画面で見るとき、メッシュ (体の見た目) を隠して骨だけ表示するか
# 書き出しは骨だけなので、隠してもゲームには影響しない
HIDE_MESH = True

FPS = 30
DURATION = 0.5  # 秒。回転1周にかける時間

# 回転の向き。ゲームで後ろ宙返りになっていたら -1 にする
FLIP_SIGN = 1.0

# 体を丸める強さ (0=伸びたまま, 1=下の TUCK_POSE の通り)
TUCK_IN_END = 0.25   # この割合の時間までに丸まりきる
TUCK_OUT_START = 0.7  # この割合の時間から伸び始める
TUCK_AT_END = 0.2    # 最後のフレームでの丸まり具合 (通常ジャンプへのつなぎ)

# 丸まった姿勢 (TUCK=1 のとき)。ボーン名: [(軸, 角度°), ...] を左から順に適用する
#   "pitch" = 体の左右軸まわり。+ で「上を向いている部分が前へ倒れる」(お辞儀の向き)
#   "yaw"   = 体の上下軸まわり。+ で「左を向いている部分が後ろへ回る」
#   どちらも Tポーズ (レストポーズ) を基準にした回転。
TUCK_POSE = {
    # 背中を丸める (お辞儀の向き)
    "mixamorig:Spine": [("pitch", 15)],
    "mixamorig:Spine1": [("pitch", 15)],
    "mixamorig:Spine2": [("pitch", 15)],
    "mixamorig:Neck": [("pitch", 15)],
    # 太もも: 下向き → 前へ持ち上げる (- で前)
    "mixamorig:LeftUpLeg": [("pitch", -100)],
    "mixamorig:RightUpLeg": [("pitch", -100)],
    # すね: 膝を曲げる (+ で後ろへ折れる)
    "mixamorig:LeftLeg": [("pitch", 130)],
    "mixamorig:RightLeg": [("pitch", 130)],
    # 腕: Tポーズの横向き → 前へ (yaw) → 少し下へ (pitch)
    "mixamorig:LeftArm": [("yaw", -80), ("pitch", 40)],
    "mixamorig:RightArm": [("yaw", 80), ("pitch", 40)],
    # 肘を曲げてすねを抱える
    "mixamorig:LeftForeArm": [("yaw", -90)],
    "mixamorig:RightForeArm": [("yaw", 90)],
}

HIPS = "mixamorig:Hips"


# ============================================================
# 補助関数
# ============================================================

def smoothstep(edge0, edge1, x):
    """edge0～edge1 の間で 0→1 になめらかに変化する"""
    if edge1 <= edge0:
        return 1.0 if x >= edge1 else 0.0
    t = max(0.0, min(1.0, (x - edge0) / (edge1 - edge0)))
    return t * t * (3.0 - 2.0 * t)


def tuck_weight(t):
    """時間の割合 t (0～1) での丸まり具合"""
    rise = smoothstep(0.0, TUCK_IN_END, t)
    fall = smoothstep(TUCK_OUT_START, 1.0, t)
    return rise * (1.0 - fall) + TUCK_AT_END * fall


def spin_angle(t):
    """時間の割合 t での宙返りの角度 (度)。ゆっくり入って速く回り、ゆっくり終わる"""
    return 360.0 * smoothstep(0.0, 1.0, t)


def body_axes(armature):
    """骨格から体の軸 (アーマチュア空間) を求める。L=体の左, U=体の上"""
    bones = armature.data.bones
    left = (bones["mixamorig:LeftUpLeg"].head_local - bones["mixamorig:RightUpLeg"].head_local).normalized()
    up = bones["mixamorig:Spine"].head_local - bones[HIPS].head_local
    up = (up - left * up.dot(left)).normalized()  # 左右軸と直交させる
    return {"pitch": left, "yaw": up}


def to_pose_rotation(pose_bone, rotations, axes, weight):
    """
    「体の軸まわりにこれだけ回す」をポーズボーンの rotation_quaternion に変換する。

    Blender のポーズボーンの回転はボーン自身のローカル軸で表す。
    アーマチュア空間の回転 R をローカルにするには、レスト姿勢 M で
        q = M^-1 * R * M   (= 軸を M^-1 で変換した、同じ角度の回転)
    とすればよい。複数の回転は左から順に適用するので、後のものを左から掛ける。
    """
    rest = pose_bone.bone.matrix_local.to_3x3().normalized()
    rest_inv = rest.inverted()
    q = Quaternion()  # 単位回転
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

    # 読み込んだジャンプのアニメは要らないので外して消す (書き出しを1アニメにするため)
    armature.animation_data_clear()
    for action in list(bpy.data.actions):
        bpy.data.actions.remove(action)

    # 全ボーンをレストポーズに戻し、回転はクォータニオンで扱う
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
    scene.frame_start = 0
    scene.frame_end = frame_count

    armature.animation_data_create()
    action = bpy.data.actions.new("DoubleJump")
    armature.animation_data.action = action

    axes = body_axes(armature)
    print("[DoubleJump] 左方向:", axes["pitch"], " 上方向:", axes["yaw"], " 前方向:", axes["pitch"].cross(axes["yaw"]))

    pose_bones = armature.pose.bones
    previous = {}  # ボーンごとの前フレームの回転 (符号の向きを揃える用)

    for frame in range(frame_count + 1):
        t = frame / frame_count
        weight = tuck_weight(t)

        targets = {name: to_pose_rotation(pose_bones[name], rotations, axes, weight)
                   for name, rotations in TUCK_POSE.items() if name in pose_bones}
        # 腰を体の左右軸まわりに回す = 宙返り。腰が回ると子のボーンもまとめて回る
        targets[HIPS] = to_pose_rotation(pose_bones[HIPS], [("pitch", FLIP_SIGN * spin_angle(t))], axes, 1.0)

        for name, q in targets.items():
            # q と -q は同じ姿勢。前フレームと向きを揃えないと補間で逆回りすることがある
            if name in previous:
                q.make_compatible(previous[name])
            previous[name] = q.copy()

            pose_bone = pose_bones[name]
            pose_bone.rotation_quaternion = q
            pose_bone.keyframe_insert("rotation_quaternion", frame=frame)

    scene.frame_set(0)
    return action


def export_gltf(armature):
    os.makedirs(os.path.dirname(OUTPUT_GLTF), exist_ok=True)
    for obj in bpy.context.scene.objects:
        obj.select_set(obj == armature)
    bpy.context.view_layer.objects.active = armature

    bpy.ops.export_scene.gltf(
        filepath=OUTPUT_GLTF,
        export_format="GLTF_SEPARATE",  # .gltf + .bin (既存ファイルと同じ形式)
        use_selection=True,              # アーマチュアだけ
        export_animations=True,
    )
    print("[DoubleJump] 書き出し:", OUTPUT_GLTF)


def main():
    clear_scene()
    armature = import_armature()
    create_animation(armature)
    export_gltf(armature)


main()
