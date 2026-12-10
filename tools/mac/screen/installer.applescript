--  GURU-600 SCREEN  ·  INSTALLATION
--
--  ▶  Cliquez sur le triangle ▶, en haut de cette fenêtre.
--  ▶  Click the ▶ triangle, at the top of this window.
--     DE: oben auf ▶ klicken · ES: haga clic en ▶ · IT: fate clic su ▶ · 中文：点击 ▶ · 日本語：▶ をクリック
--
--  Guru-600 Screen est gratuit et n'est pas signé par Apple : téléchargé par le navigateur, macOS
--  le bloquerait. Ce script le télécharge depuis guru-600.com, l'installe dans Applications
--  et l'ouvre. Rien d'autre : chaque ligne est lisible ci-dessous.
--  Guru-600 Screen is free and not signed by Apple. This script downloads it from guru-600.com,
--  installs it in Applications and opens it. Nothing else: every line is readable below.
--
-- ------------------------------------------------------------------------------------------

property appURL : "https://guru-600.com/telecharger/Guru-600-Screen-Mac.zip"

on run argv
	set lang to text 1 thru 2 of (user locale of (system info))
	if lang is "fr" then
		set t to {"Installer Guru-600 Screen ?" & return & return & "Guru-600 Screen va être téléchargé depuis guru-600.com, placé dans votre dossier Applications, puis ouvert. Branchez le FM-1 par USB : l'écran du Guru-600 s'affiche en grand.", "Annuler", "Installer", "Téléchargement impossible. Vérifiez votre connexion à Internet, puis recommencez.", "Guru-600 Screen est installé dans Applications.", "OK", "Téléchargement…", "Installation…"}
	else if lang is "de" then
		set t to {"Guru-600 Screen installieren?" & return & return & "Guru-600 Screen wird von guru-600.com geladen, in Ihren Ordner Programme gelegt und dann geöffnet. Schließen Sie den FM-1 per USB an: Der Bildschirm des Guru-600 erscheint groß.", "Abbrechen", "Installieren", "Download nicht möglich. Prüfen Sie Ihre Internetverbindung und versuchen Sie es erneut.", "Guru-600 Screen ist im Ordner Programme installiert.", "OK", "Download…", "Installation…"}
	else if lang is "es" then
		set t to {"¿Instalar Guru-600 Screen?" & return & return & "Guru-600 Screen se descargará de guru-600.com, se colocará en su carpeta Aplicaciones y se abrirá. Conecte el FM-1 por USB: la pantalla del Guru-600 aparece en grande.", "Cancelar", "Instalar", "No se pudo descargar. Compruebe su conexión a Internet e inténtelo de nuevo.", "Guru-600 Screen está instalado en Aplicaciones.", "OK", "Descargando…", "Instalando…"}
	else if lang is "it" then
		set t to {"Installare Guru-600 Screen?" & return & return & "Guru-600 Screen verrà scaricato da guru-600.com, messo nella cartella Applicazioni e aperto. Collegate il FM-1 via USB: lo schermo del Guru-600 appare in grande.", "Annulla", "Installa", "Download non riuscito. Controllate la connessione a Internet e riprovate.", "Guru-600 Screen è installato in Applicazioni.", "OK", "Download…", "Installazione…"}
	else if lang is "zh" then
		set t to {"安装 Guru-600 Screen？" & return & return & "将从 guru-600.com 下载 Guru-600 Screen，放入“应用程序”文件夹并打开。用 USB 连接 FM-1：Guru-600 的屏幕会放大显示。", "取消", "安装", "无法下载。请检查网络连接后重试。", "Guru-600 Screen 已安装到“应用程序”。", "好", "正在下载…", "正在安装…"}
	else if lang is "ja" then
		set t to {"Guru-600 Screen をインストールしますか？" & return & return & "guru-600.com から Guru-600 Screen をダウンロードし、「アプリケーション」フォルダに入れて開きます。FM-1 を USB で接続すると、Guru-600 の画面が大きく表示されます。", "キャンセル", "インストール", "ダウンロードできませんでした。インターネット接続を確認して、もう一度お試しください。", "Guru-600 Screen を「アプリケーション」にインストールしました。", "OK", "ダウンロード中…", "インストール中…"}
	else
		set t to {"Install Guru-600 Screen?" & return & return & "Guru-600 Screen will be downloaded from guru-600.com, placed in your Applications folder, then opened. Connect the FM-1 by USB: the Guru-600's screen shows large.", "Cancel", "Install", "The download failed. Check your Internet connection and try again.", "Guru-600 Screen is installed in Applications.", "OK", "Downloading…", "Installing…"}
	end if

	-- the Guru-600's icon, in this installer's bundle (else macOS's own)
	try
		set ico to (item 1 of argv) as alias -- (the Guru-600's icon, given by the launcher)
	on error
		set ico to note
	end try

	-- (the Script Editor's window out of the way: only the Guru-600's own windows are seen)
	try
		tell application "Script Editor" to set miniaturized of every window to true
	end try
	display dialog (item 1 of t) buttons {item 2 of t, item 3 of t} default button 2 cancel button 1 with title "Guru-600 Screen" with icon ico

	set progress total steps to 3
	set progress description to "Guru-600 Screen"
	set progress additional description to (item 7 of t)
	set progress completed steps to 1

	set tmp to do shell script "mktemp -d /tmp/guru600s.XXXXXX"
	try
		do shell script "curl -fsSL --retry 2 " & quoted form of appURL & " -o " & quoted form of (tmp & "/g.zip") & " && ditto -x -k " & quoted form of (tmp & "/g.zip") & " " & quoted form of tmp
	on error
		do shell script "rm -rf " & quoted form of tmp
		display dialog (item 4 of t) buttons {item 6 of t} default button 1 with title "Guru-600 Screen" with icon stop
		return
	end try

	set progress additional description to (item 8 of t)
	set progress completed steps to 2
	set src to quoted form of (tmp & "/Guru-600 Screen.app")
	set cmd to "rm -rf '/Applications/Guru-600 Screen.app' && ditto " & src & " '/Applications/Guru-600 Screen.app' && xattr -dr com.apple.quarantine '/Applications/Guru-600 Screen.app'"
	try
		do shell script cmd
	on error
		-- (an account without the right to write in Applications: macOS asks for an administrator's password)
		do shell script cmd with administrator privileges
	end try
	do shell script "rm -rf " & quoted form of tmp
	set progress completed steps to 3

	do shell script "open '/Applications/Guru-600 Screen.app'"
	display dialog (item 5 of t) buttons {item 6 of t} default button 1 with title "Guru-600 Screen" with icon ico giving up after 8
	try
		tell application "Script Editor" to quit saving no
	end try
end run
