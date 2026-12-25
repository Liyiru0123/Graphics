# Assignment 2 · 山间木屋交接

分支 codex/assignment2-outdoor。整合入口为 poslight/poslight/poslight.cpp，室内模块为同目录 cabin.h，地形与植被模块分别为 outdoor_terrain 和 outdoor_vegetation。木屋和室外共用相机，窗外直接显示程序生成的地形。

## 运行

使用 Visual Studio 2022 打开 first_programs/graphics_examples/graphics_examples.sln，启动项目选 postlight，配置 Release / x64。也可在仓库根目录的 VS 开发者终端执行：

    msbuild first_programs/graphics_examples/postlight/postlight.vcxproj /p:Configuration=Release /p:Platform=x64

直接构建上述项目后，在 first_programs/graphics_examples/postlight/x64/Release 目录运行 postlight.exe，保留同目录的 models 文件夹、poslight.vert 和 poslight.frag。

WASD 行走，鼠标或方向键转向，靠近左门按 E 开关门。打开后门口碰撞会解除，可以直接走到室外草地。Home 重置相机，R 在当前天气下重新生成地形、植被和水流，T 切换草地纹理，Y 切换晴天、薄雾和夜晚，O 切换旧作业场景，Esc 退出。

## 当前进度

- 室内已有木纹、窗边长椅、书架、门框、旋转木门、家具碰撞、壁炉暖光、火焰和火星粒子。橘猫会巡游，跳上床后会朝玩家转身入睡。L 切换吊灯，靠近窗边按 G 开关两扇玻璃窗。双坡屋顶带屋檐和椽木。猫和双门衣柜分别从 models 文件夹中的两个 GLB 文件加载。详见[模型来源和许可](models/SOURCES.txt)、[独立衣柜建模脚本](tools/make_wardrobe.py)、[灯光对比](docs/model-lighting.png)和[猫咪睡姿](docs/sleeping-cat.png)。
- 室外已有随机地形、植被和门前小路。原先周围高度始终为正，木屋像在坑底。现在草地围绕零高度起伏，山脊从距中心 30 米处开始渐入，木屋周围保持宽阔平缓的平台。
- Y 向上，木屋中心 (0,0,0)，宽 12、深 10、檐墙高 5、屋脊约 7.4。眼高 1.65，初始朝 -Z，门在 -X 侧，沿 z=0 向 x=-25 走。地形平地范围 |x|≤14、|z|≤13，小路平地区 x=-32 至 -5、|z|≤5。修改地形时保持地面高度查询、植被和网格一致。

## 验证与后续

- 已通过 Release x64 编译。碰撞采样验证关门阻挡、开门后可走到 x=-25。32 个种子的高度采样验证地基和小路齐平，半径 25 米内约为 -0.38 至 +0.39 米。
- 已完成启动检查：木屋室内木纹、窗景、家具、壁炉光效和火焰粒子可以正常显示。门碰撞逻辑已调整为开门后解除，室外地形、门外平整草地通道和山脊使用同一套地面高度查询。最终演示前仍应完整走一遍门口路线。
- 最终提交前仍需由团队完成异机测试、演示视频、报告引用与 AI 披露，以及提交文件夹整理。
室外进度详见 [OUTDOOR_MODULE_HANDOFF.md](OUTDOOR_MODULE_HANDOFF.md)。已接入随地形高度更新的流动水面，T 切换纹理，Y 切换天气。合并后需复查河岸、窗景和室内雾效。
