#!/usr/bin/env bash
set -e

# ===============================
# 可修改运行用户
# ===============================
RUN_USER="yu"

echo ">>> 更新系统并安装基础组件..."

pacman -Syu --noconfirm

# X11 + SDDM
pacman -S --noconfirm \
    xorg-server xorg-xinit xorg-xrandr \
    sddm \
    xf86-video-intel

# Qt6 + 运行环境
pacman -S --noconfirm \
    qt6-base qt6-declarative qt6-webengine qt6-quickcontrols2 \
    fcitx5 fcitx5-qt fcitx5-configtool \
    picom firefox \
    x11vnc

# ===============================
# SDDM 自动登录
# ===============================
echo ">>> 配置 SDDM 自动登录..."

cat >/etc/sddm.conf <<EOF
[Autologin]
User=$RUN_USER
Session=os-desktop
EOF

systemctl enable sddm

# ===============================
# Picom 配置
# ===============================
mkdir -p /usr/share/intaios
chmod -R 777 /usr/share/intaios

cat >/usr/share/intaios/picom.conf <<EOF
backend = "glx";
vsync = true;
unredir-if-possible = false;

shadow = false;
shadow-radius = 12;
shadow-opacity = 0.5;
shadow-offset-x = -12;
shadow-offset-y = -12;

fading = true;
fade-in-step = 0.03;
fade-out-step = 0.03;

corner-radius = 0;
detect-client-opacity = true;
transparent-clipping = false;
EOF

# ===============================
# X11 Session（关键）
# ===============================
echo ">>> 创建 OS Desktop Session..."

mkdir -p /usr/share/xsessions

cat >/usr/share/xsessions/os-desktop.desktop <<EOF
[Desktop Entry]
Name=OS Desktop
Comment=OS Desktop
Exec=/usr/local/bin/os-desktop
Type=Application
EOF

# ===============================
# 用户 X11 启动环境（核心）
# ===============================
echo ">>> 配置 $RUN_USER 的 .xprofile"

sudo -u "$RUN_USER" bash <<EOF
cat > /home/$RUN_USER/.xprofile <<'EOP'
# ===== 输入法 =====
export GTK_IM_MODULE=fcitx
export QT_IM_MODULE=fcitx
export XMODIFIERS=@im=fcitx

# [修复3] 电源管理 (可选，防止自动黑屏)
xset s off      # 禁用屏幕保护
xset -dpms      # 禁用电源节能
xset s noblank  # 禁止黑屏

fcitx5 -d --replace

# ===== 日志等级 =====
export OS_LOG_LEVEL=INFO

# ===== 合成器 =====
picom -b --config /usr/share/intaios/picom.conf > /tmp/picom.log 2>&1

# ===== 远程 VNC（可选）=====
x11vnc -forever -nopw -create -display :0 > /tmp/x11vnc.log 2>&1 &
EOP

chmod +x /home/$RUN_USER/.xprofile
EOF

# ===============================
# Firefox kiosk policy（可选）
# ===============================
echo ">>> 配置 Firefox kiosk policy"

sudo -u "$RUN_USER" mkdir -p /home/$RUN_USER/.mozilla/firefox/kiosk

cat >/home/$RUN_USER/.mozilla/firefox/kiosk/policies.json <<EOF
{
  "policies": {
    "DisableAppUpdate": true,
    "DisableDeveloperTools": true,
    "DisablePrivateBrowsing": true
  }
}
EOF

chown -R "$RUN_USER:$RUN_USER" /home/$RUN_USER/.mozilla

echo ">>> 初始化完成，请重启系统"
