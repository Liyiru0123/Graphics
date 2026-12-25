# Assignment 2 · 山间木屋交接

分支 codex/assignment2-outdoor。整合入口为 poslight/poslight/poslight.cpp，室内模块为同目录 cabin.h，地形与植被模块分别为 outdoor_terrain 和 outdoor_vegetation。木屋和室外共用相机，窗外直接显示程序生成的地形。

## 运行

使用 Visual Studio 2022 打开 first_programs/graphics_examples/graphics_examples.sln，启动项目选 postlight，配置 Release / x64。也可在仓库根目录的 VS 开发者终端执行：

    msbuild first_programs/graphics_examples/postlight/postlight.vcxproj /p:Configuration=Release /p:Platform=x64

直接构建上述项目后，在 first_programs/graphics_examples/postlight/x64/Release 目录运行 postlight.exe，保留同目录的 poslight.vert 和 poslight.frag。

WASD 行走，鼠标或方向键转向，靠近左门按 E 开关门。门向内开，站在门扇扫过的位置会挡住它，可退到距门约 2.5 米处操作。Home 重置相机，R 重新生成地形和植被，O 切换旧作业场景，Esc 退出。

## 当前进度

- 室内已有木纹、窗边长椅、书架、门框、旋转木门、家具碰撞、壁炉暖光、火焰和火星粒子。三花猫沿六个停留点巡游，门把手按 E 下压后开关门。床品及窗边坐垫使用曲面布纹，室内已添加方向光阴影。床架和柜体仍需替换为外部模型。
- 室外已有随机地形、植被和门前小路。原先周围高度始终为正，木屋像在坑底。现在草地围绕零高度起伏，山脊从距中心 42 米处开始渐入。
- Y 向上，木屋中心 (0,0,0)，宽 12、深 10、高 5。眼高 1.65，初始朝 -Z，门在 -X 侧，沿 z=0 向 x=-25 走。地形平地范围 |x|≤14、|z|≤13，小路平地区 x=-32 至 -5、|z|≤5。修改地形时保持地面高度查询、植被和网格一致。

## 验证与后续

- 已通过 Release x64 编译。碰撞采样验证关门阻挡、开门后可走到 x=-25。32 个种子的高度采样验证地基和小路齐平，半径 25 米内约为 -0.38 至 +0.39 米。
- 待实机检查：按 R 多次，从窗边和门外观察坡度，走到路尽头再返回，检查地板闪烁、植被遮挡和开关门。关门时避开门扇。
- 待完成：导入床和柜子两个外部模型、晴天与薄雾切换、原创壁炉法线说明、引用与 AI 披露、异机测试和提交材料。
室外进度详见 [OUTDOOR_MODULE_HANDOFF.md](OUTDOOR_MODULE_HANDOFF.md)。已接入随地形高度更新的流动水面，T 切换纹理，Y 切换天气。合并后需复查河岸、窗景和室内雾效。
