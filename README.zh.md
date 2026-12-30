<p align="center">
<a href="README.md">English</a> · <a href="README.fr.md">Français</a> · <a href="README.de.md">Deutsch</a> · <a href="README.es.md">Español</a> · <a href="README.it.md">Italiano</a> · <b>中文</b> · <a href="README.ja.md">日本語</a>
</p>

<br>

<p align="center"><img src="media/banner-zh.png" alt="Guru-600, a Prophet-600 tribute" width="100%"></p>

<h3 align="center">Prophet-600，在口袋合成器中重生。</h3>

<p align="center">一款免费固件，将 M-VAVE FM-1 变成 Prophet-600 模拟器，<br>拥有 255 个音色、MORPH、完整的编辑器，以及适配各种屏幕的应用。</p>

<p align="center">
<a href="https://github.com/MarcGoudy/guru-600/releases/latest"><img src="https://img.shields.io/github/v/release/MarcGoudy/guru-600?style=flat-square&label=version&color=d65440" alt="Version"></a>
<a href="https://github.com/MarcGoudy/guru-600/releases"><img src="https://img.shields.io/github/downloads/MarcGoudy/guru-600/total?style=flat-square&label=downloads&color=2e9e5b" alt="Downloads"></a>
<a href="LICENSE"><img src="https://img.shields.io/badge/license-GPL--3.0-3a8fd9?style=flat-square" alt="GPL-3.0"></a>
<a href="https://github.com/MarcGoudy/guru-600/stargazers"><img src="https://img.shields.io/github/stars/MarcGoudy/guru-600?style=flat-square&color=e0a526" alt="Stars"></a>
<img src="https://img.shields.io/badge/languages-7-8b5cf6?style=flat-square" alt="7 languages">
</p>

<p align="center"><b>1.10 新增：六条音轨、六列调音台，以及六个通道的 MIDI。</b>自 1.9 起：每个鼓件独立调音、P600 的连续波形，以及 FM-1 直连蓝牙 MIDI 键盘。</p>

<br>

<p align="center"><img src="media/fm1-guru-600.webp" alt="运行 Guru-600 的 M-VAVE FM-1" width="760"></p>

<br>

<p align="center">
<a href="https://marcgoudy.github.io/guru-600/"><img src="media/btn-install-zh.png" alt="在浏览器中安装" width="200"></a>&nbsp;
<a href="https://guru-600.com/editor/"><img src="media/btn-editor-zh.png" alt="打开编辑器" width="200"></a>&nbsp;
<a href="https://guru-600.com/app/"><img src="media/btn-try-zh.png" alt="没有 FM-1 也能试用" width="200"></a>&nbsp;
<a href="https://github.com/MarcGoudy/guru-600/releases/latest"><img src="media/btn-download-zh.png" alt="下载应用和指南" width="200"></a>
</p>

<br>

## 1.10 新增

<table>
<tr>
<td width="33%" valign="top" align="center"><img src="media/n-six-tracks.webp" width="240" alt="HOME › MIXER"><br><br><b>六条音轨</b><br><sub>新增两条音轨 T5 和 T6：同时六个音色，各有自己的引擎，包括 PHYS。MIXER 页面将它们并排显示，工程会保存全部六条。</sub></td>
<td width="33%" valign="top" align="center"><img src="media/n-glo-six.webp" width="240" alt="GLO"><br><br><b>六张卡片的 GLO</b><br><sub>GLO 快捷屏幕显示六条音轨的音量。四个旋钮调节 T1 至 T4，选中 T5 或 T6 时调节 T3 至 T6。</sub></td>
<td width="33%" valign="top" align="center"><img src="media/n-midi-six.webp" width="240" alt="MENU › MIDI"><br><br><b>六个通道的 MIDI</b><br><sub>T5 CHANNEL 和 T6 CHANNEL，以六个通道为一组的 MIDI IN，MIDI LEARN 直到 T6，MIDI KNOBS 调节六条音轨的音量（CC80 至 CC85）。</sub></td>
</tr>
</table>

<p align="center"><sub>六个乐曲列表，每条音轨一个。编辑器中：音轨页有六条通道，乐曲页有六个列表，可选择音轨 1 至 6。</sub></p>

<br>

## 自 1.9 起

<table>
<tr>
<td width="33%" valign="top" align="center"><img src="media/n-tunes.webp" width="240" alt="DRUM › EDIT › TUNES"><br><br><b>鼓件调音</b><br><sub>DRUM 轨的八个鼓件各有独立音高，范围 −12 到 +12 个半音，还可以只在某一步设置不同音高：比如最后一拍的底鼓稍高一些。</sub></td>
<td width="33%" valign="top" align="center"><img src="media/n-shape.webp" width="240" alt="P600 › EDIT › SHAPE"><br><br><b>连续波形</b><br><sub>SHAPE 让 P600 的每个振荡器从锯齿波平滑过渡到三角波，再到脉冲波，0 到 100 %：在 FM-1 上可调，在编辑器中是一条滑杆。</sub></td>
<td width="33%" valign="top" align="center"><img src="media/n-keyboard.webp" width="240" alt="MENU › NETWORK › KEYBOARD"><br><br><b>蓝牙 MIDI 键盘</b><br><sub>FM-1 可自行连接蓝牙 MIDI 键盘或另一台 FM-1：无需线缆，无需电脑，即可演奏。</sub></td>
</tr>
</table>

<p align="center"><sub>MENU › AUDIO › SOUND FX：Felucca 的出厂音色可带效果载入，也可不带效果载入，方便使用你自己的效果。<br>鼓件调音源自 u/DeadlyDolphins 的创意。</sub></p>

<br>

## 自 1.8 起

<table>
<tr>
<td width="33%" valign="top" align="center"><img src="media/n-song.webp" width="240" alt="GLO › SONG"><br><br><b>样式与歌曲</b><br><sub>八个工程共享 126 个样式，每条音轨一份 16 项的列表，歌曲依次播放列表，演奏中即可切换样式，按小节或立即切换。</sub></td>
<td width="33%" valign="top" align="center"><img src="media/n-follow.webp" width="240" alt="SEL › FOLLOW"><br><br><b>和弦跟随</b><br><sub>只需写一次的贝斯或琶音会跟随另一条音轨弹奏的和弦：以 C 写成，会随和弦转到 F，再转到 G。</sub></td>
<td width="33%" valign="top" align="center"><img src="media/n-midi-wifi.webp" width="240" alt="MENU › NETWORK › MIDI"><br><br><b>全程无线</b><br><sub>MIDI 也可经由 Wi-Fi 传输：编辑器和模拟器无需连线即可连接 FM-1，接在其 MIDI 接口上的键盘也能无线使用。</sub></td>
</tr>
<tr>
<td width="33%" valign="top" align="center"><img src="media/n-projects.webp" width="240" alt="SAVE › PROJECT"><br><br><b>八个工程</b><br><sub>A 至 H 共八个槽位：每个工程保存一首完整的歌曲，包括音色、速度和混音。</sub></td>
<td width="33%" valign="top" align="center"><img src="media/n-editor.webp" width="240" alt="SEQUENCER"><br><br><b>更清晰的编辑器</b><br><sub>标签页按三种颜色分组；SEQUENCER 页显示正在编写的样式（PATTERN ▶ 12），点击即可换成另一个。</sub></td>
<td width="33%" valign="top" align="center"><img src="media/n-env-fm6.webp" width="240" alt="ENV"><br><br><b>FM6 与 ENV 页面</b><br><sub>在 FM6 音轨上，ENV 页面会提示它不起作用：每个 FM6 音色都有自己的包络。</sub></td>
</tr>
</table>

<br>

## 自 1.7 起：无线连接

<table>
<tr>
<td width="33%" valign="top" align="center"><img src="media/n-bluetooth.webp" width="240" alt="Bluetooth MIDI"><br><br><b>Bluetooth MIDI</b><br><sub>FM-1 在手机、平板或电脑上显示为无线 MIDI 键盘：应用可以演奏它的音色，它的琴键也可以演奏应用。</sub></td>
<td width="33%" valign="top" align="center"><img src="media/n-wifi.webp" width="240" alt="Wi-Fi"><br><br><b>Wi-Fi</b><br><sub>加入家中的网络，或在舞台上让 FM-1 自建网络，无需路由器。在编辑器中选择网络：FM-1 会列出它能接收到的网络。</sub></td>
<td width="33%" valign="top" align="center"><img src="media/n-link.webp" width="240" alt="Ableton Link"><br><br><b>Ableton Link</b><br><sub>将 CLK 设为 LINK：速度、启动和停止与 Ableton Live 及所有 Link 应用共享，FM-1 会从下一小节开始。</sub></td>
</tr>
</table>

<p align="center"><sub>屏幕顶部的 Wi-Fi 和 Bluetooth 图标显示连接状态，就像手机一样。</sub></p>

<p align="center"><b>内置救援：m-bootloader</b><br>它随 Guru-600 一起安装，从开机起就守护 FM-1。开机时按住 <b>PLAY</b> 进入救援菜单，按住 <b>REC</b> 进入更新模式：即使 FM-1 无法启动，也能重新安装固件。</p>

<br>

## 有什么用？

一件真正握在手中的乐器，拥有自己的音色、旋钮和音序器，无需任何线缆即可融入你的整套设备：

- **演出或排练**<br>电脑上的 Ableton Live 演奏鼓和铺底，FM-1 演奏贝斯或主旋律。借助 Link，一切保持同一速度并同时开始。
- **和朋友一起**<br>朋友在 iPad 上用 Link 应用，你用 FM-1，连在同一网络或 FM-1 自建的热点上：无需任何设置即可同步。
- **作曲**<br>无线地把你在 FM-1 琴键上的演奏录进 Logic 或 GarageBand，坐在沙发上就行。
- **更进一步**<br>iPad 上的鼓机或音序器，比 FM-1 自带的更丰富，可以演奏 FM-1 的音色。

<br>

## 亮点

<table>
<tr>
<td width="33%" valign="top" align="center"><img src="media/f-p600.webp" width="240" alt="真正的 P600 声音"><br><br><b>真正的 P600 声音</b><br><sub>两个带同步的振荡器、带独立包络的 24 dB 滤波器、Poly-Mod、LFO、齐奏。还有 1982 年做不到的：高通、12 dB 斜率、副振荡器、噪声、第二个 LFO。</sub></td>
<td width="33%" valign="top" align="center"><img src="media/f-sounds.webp" width="240" alt="255 个音色"><br><br><b>255 个音色</b><br><sub>100 个沿用原名的 Prophet-600 出厂程序、100 个社区音色，以及 55 个专为 Guru-600 打造的音色。按住 ENV 并转动 PRESETS：每一档跳十个音色。</sub></td>
<td width="33%" valign="top" align="center"><img src="media/f-morph.webp" width="240" alt="MORPH 与 MUTATE"><br><br><b>MORPH 与 MUTATE</b><br><sub>用一个旋钮从一个音色平滑过渡到另一个，或一步生成某个音色的全新变体。将结果保存在你的 55 个位置之一。</sub></td>
</tr>
<tr>
<td width="33%" valign="top" align="center"><img src="media/f-chords.webp" width="240" alt="和弦、音阶与音序器"><br><br><b>和弦、音阶与音序器</b><br><sub>和弦记忆、音阶、琶音器，以及四轨 64 步音序器，支持歌曲和工程。</sub></td>
<td width="33%" valign="top" align="center"><img src="media/f-big.webp" width="240" alt="隔着房间也看得清"><br><br><b>隔着房间也看得清</b><br><sub>你正在调节的数值以大字显示。屏幕阅读器为盲人和视障乐手朗读 FM-1 的内容。</sub></td>
<td width="33%" valign="top" align="center"><img src="media/f-mixer.webp" width="240" alt="一整个工作室"><br><br><b>一整个工作室</b><br><sub>六条音轨、另外十三种声音引擎、调音台、每个音色独立的均衡器、效果器。你的 MIDI 键盘旋钮即插即用。</sub></td>
</tr>
</table>

<br>

## 每一页都栩栩如生

<p align="center"><img src="media/pages-wall.webp" alt="Guru-600 的十二个页面，每页都有专属的动画画面" width="100%"></p>

<p align="center"><sub>每一页都会描绘你正在塑造的内容：包络、LFO、滤波器、混响，以及你所演奏内容的频谱。</sub></p>

<br>

## 编辑器

<p align="center"><img src="media/editor.webp" alt="Guru-600 编辑器" width="820"></p>

整台 FM-1 呈现在你的电脑屏幕上：一块受 Prophet-600 启发的面板，并配有键盘，涵盖音色、音序器、歌曲、效果、混音、工程、采样、完整备份、Wi-Fi 以及所有设置。可在浏览器中运行，也可作为 Mac 和 Windows 应用程序使用，支持 7 种语言。

<b>还没有 FM-1？</b>Guru-600 也能独立运行，支持 Mac、PC、平板或手机： <a href="https://guru-600.com/app/">guru-600.com/app</a>.

<br>

## 3 步上手

<table>
<tr>
<td width="33%" align="center"><h1>1</h1><b>连接</b><br><sub>用 USB <b>数据</b>线将 FM-1 连接到电脑。</sub></td>
<td width="33%" align="center"><h1>2</h1><b>打开</b><br><sub>在 Chrome、Edge、Brave 或 Opera 中打开<a href="https://marcgoudy.github.io/guru-600/">安装页面</a>。</sub></td>
<td width="33%" align="center"><h1>3</h1><b>安装</b><br><sub>点击<b>安装</b>并保持线缆连接：页面会自动完成你的 FM-1 所需的一到三个步骤。</sub></td>
</tr>
</table>

<p align="center"><sub>用户指南（PDF，7 种语言）、编辑器以及 Mac 和 Windows 应用程序都在<a href="https://github.com/MarcGoudy/guru-600/releases/latest">最新发布版本</a>中。</sub></p>

<br>

## 常见问题

<details>
<summary><b>我可以恢复到官方固件吗？</b></summary>
<br>
可以，随时都行：用 M-VAVE 自己的更新工具重新安装 M-VAVE 固件即可。请先在编辑器的 BACKUP 页面进行备份：当你回到 Guru-600 时，FM-1 会和你离开时一模一样。
</details>

<details>
<summary><b>更新时我的音乐会丢失吗？</b></summary>
<br>
不会：新版本会保留你的音色、工程和设置。新版本发布时编辑器会提醒你，并直接完成安装。
</details>

<details>
<summary><b>支持哪些 Wi-Fi 网络？</b></summary>
<br>
使用 WPA2 或 WPA2/WPA3 混合模式的 2.4 GHz 网络：大多数家用路由器都支持。仅限 5 GHz 或 6 GHz 的网络对 FM-1 不可见。密码在编辑器中输入并通过 USB 发送；FM-1 只保存由密码生成的密钥。
</details>

<details>
<summary><b>编辑器可以不接线使用吗？</b></summary>
<br>
可以，自 1.8 起：通过 Mac 的网络 MIDI 会话（音频 MIDI 设置）经由 Wi-Fi 使用。模拟器的连接方式相同；Screen 需要 USB 线。固件更新仍需通过线缆进行。
</details>

<details>
<summary><b>支持哪些浏览器？</b></summary>
<br>
Chrome、Edge、Brave、Opera 及其他基于 Chrome 的浏览器。Safari 无法与 FM-1 通信。
</details>

<details>
<summary><b>我的 MIDI 键盘能用吗？</b></summary>
<br>
能，可通过 USB、MIDI 接口或 Bluetooth 连接。Arturia KeyStep 开箱即用：它的旋钮可以控制 FM-1 的旋钮、滤波器、包络以及各轨音量：出厂 D 库控制 T1 至 T4，T5 和 T6 使用 CC84 和 CC85。
</details>

<details>
<summary><b>安全吗？</b></summary>
<br>
Guru-600 已在 FM-1 上经过测试，迄今没有已知故障。与所有自由软件一样，它不提供任何担保：如果你的 FM-1 损坏或运行异常，作者不承担任何责任。 如果安装意外中断，内置的 m-bootloader 也能让你重新装回固件：开机时按住 REC。
</details>

<br>

## 发现 bug，或有新想法？

请在 <a href="https://github.com/MarcGoudy/guru-600/issues">Issues</a>（bug）或 <a href="https://github.com/MarcGoudy/guru-600/discussions">Discussions</a>（想法）中告诉我们。没有 GitHub 账号：guru600fm1@gmail.com

<br>

## 致谢与许可

Guru-600 由 Marc Massé 开发，基于 Leo Kuroshita 的 <a href="https://github.com/hugelton/Felucca">Felucca</a>，并保留了其音轨（Guru-600 中为六条）、声音引擎、音序器和效果器。无线部分来自 <a href="https://github.com/charlesvestal/fm1-base">fm1-base</a>（Charles Vestal）、Optimist 无线协议栈（Henri David）和 Arctic Scream（PolarPatch）；它通过 <a href="https://github.com/jvitkauskas/m-bootloader">m-bootloader</a>（Julius Vitkauskas）启动。它是采用 <b>GNU GPL-3.0</b> 许可的自由软件：本仓库包含完整源代码、工具和 FM-1 模拟器。如需构建固件，请参阅 <a href="firmware/BUILDING.md">firmware/BUILDING.md</a>。

<sub>Prophet-600 是其所有者的商标；Guru-600 与 Sequential 无关联。M-VAVE 和 FM-1 是其各自所有者的商标。Ableton Link 是 Ableton 的商标。</sub>
