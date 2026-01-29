ssh root@192.168.40.21

[root@arch ~]# cat /etc/sddm.conf
[Autologin]
User=zack
Session=qt-app-session

[root@arch ~]# cat /usr/share/xsessions/qt-app-session.desktop

[Desktop Entry]
Name=Qt Application Session
Comment=Start custom Qt UI application
Exec=/usr/local/bin/kde-custom-app
Type=Application

[root@arch ~]# ll /usr/local/bin/kde-custom-app
-rwxr-xr-x 1 root root 89K 12月12日 15:02 /usr/local/bin/kde-custom-app
[root@arch ~]# sudo chmod +x /usr/local/bin/kde-custom-app
[root@arch ~]# cat ~/.xsession
#!/bin/bash
/usr/local/bin/kde-custom-app
[root@arch ~]# ll /usr/local/bin/kde-custom-app
-rwxr-xr-x 1 root root 89K 12月12日 15:02 /usr/local/bin/kde-custom-app
[root@arch ~]# chmod +x ~/.xsession
[root@arch ~]# cat /etc/sddm.conf
[Autologin]
User=zack
Session=qt-app-session




要确保在系统重启后 zack 用户自动登录并启动 Qt 程序，可以按照以下步骤配置 sddm 或其他登录管理器。

1. 设置 sddm 自动登录 zack 用户

首先，确保 sddm 自动登录 zack 用户，并配置在登录后启动 Qt 程序。

步骤：

编辑 sddm 配置文件：
使用以下命令编辑 sddm 的配置文件：

sudo nano /etc/sddm.conf


设置自动登录 zack 用户：
在 [Autologin] 部分，设置 User=zack 和 Session=qt-app-session（或你的自定义 Qt 会话名称）：

[Autologin]
User=zack
Session=qt-app-session


设置 Qt 程序启动：
确保 /usr/share/xsessions/qt-app-session.desktop 或 /home/zack/.xprofile 启动你的 Qt 程序。若是使用 .xprofile，请确保其在 zack 用户主目录下：

nano ~/.xprofile


在该文件中，添加启动 Qt 程序的命令：

```
#!/bin/bash

export GTK_IM_MODULE=fcitx
export QT_IM_MODULE=fcitx
export XMODIFIERS=@im=fcitx

fcitx5 -d --replace

export OS_LOG_LEVEL=INFO

/usr/local/bin/kde-custom-app &

x11vnc -forever -nopw -create -display :0 &

(
  sleep 2
  picom -b --config /usr/share/intaios/picom.conf > /tmp/picom.log 2>&1
  
) &

```


确保 ~/.xprofile 可执行：

sudo chmod +x /home/zack/.xprofile


重启计算机：
然后重启计算机，sddm 将自动登录 zack 用户，并且启动 Qt 程序。

sudo reboot

2. 关于 sddm 是安装为 root 还是 zack 用户：

sddm 安装：
sddm 是通过 root 用户安装的，因为它是系统级的服务，不是特定于某个用户的应用程序。

但是，自动登录设置是针对 zack 用户的，因此需要在 /etc/sddm.conf 中指定 zack 用户，而不是 root 用户。

/etc/sddm.conf：
sddm.conf 是全局配置文件，它是由 root 用户修改的，用来指定系统登录和自动登录的设置。

总结：

sddm 作为系统服务安装，并使用 root 权限。

自动登录配置针对用户（如 zack），所以设置在 /etc/sddm.conf 中的 [Autologin] 部分。

启动 Qt 程序的配置文件放在 zack 用户的主目录下，通常是 ~/.xprofile。


sudo pacman -S firefox
sudo pacman -S qt6-webengine
