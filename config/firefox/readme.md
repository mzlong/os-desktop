一、Firefox policies.json 放置目录（官方标准）
✅ Linux（你当前 Qt 桌面系统 / Arch / Ubuntu 都适用）
/usr/lib/firefox/distribution/policies.json


📌 这是最常用、最稳定的路径

二、不同发行版的差异（重要）
1️⃣ Arch Linux / Manjaro
/usr/lib/firefox/distribution/policies.json


如果你是 firefox-esr：

/usr/lib/firefox-esr/distribution/policies.json

2️⃣ Ubuntu / Debian
/usr/lib/firefox/distribution/policies.json


（Snap 版 不推荐，路径极其麻烦）

3️⃣ Flatpak Firefox（⚠️ 不推荐用于 Kiosk）
~/.var/app/org.mozilla.firefox/config/firefox/distribution/policies.json


但：

沙箱限制多

快捷键更难控

不适合 kiosk

4️⃣ macOS（给你备用）
/Applications/Firefox.app/Contents/Resources/distribution/policies.json
