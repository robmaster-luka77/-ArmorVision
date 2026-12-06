# WorkBuddy 在 Ubuntu/Linux 上的安装指令文档

> 用途：本文件是一份「可交给其他 AI 逐条执行」的安装指令，目标是在 Ubuntu 上装好 WorkBuddy。
> 使用方式：把本文件内容整体复制，贴给豆包 / 通义 / ChatGPT 等任意 AI，让它按步骤帮你在 Ubuntu 终端里执行。

---

## 一、结论先行（先说清楚）

- **WorkBuddy 支持 Linux**，但官方官网不直接提供 Linux 的下载入口（Win / Mac 一键下载，Linux 需要手动下载 .deb 包）。
- 有官方更新接口可以直接下载 Linux 安装包（.deb 格式）。
- **必踩一个坑**：装完后直接双击图标打不开，会报 `SUID sandbox helper` 错误，必须给启动命令加 `--no-sandbox` 参数。
- 安装完成后需要登录腾讯账号（微信 / 手机号）才能使用。

---

## 二、环境要求

- 操作系统：Ubuntu 20.04 / 22.04 / 24.04 或其他主流 Linux（Debian 系，能用 dpkg 即可）
- 架构：AMD64 / x86_64（绝大多数电脑是这个）；ARM64（少数开发板）
- 需要能联网

---

## 三、完整安装步骤（逐条执行）

### 第 1 步：确认系统架构

```bash
uname -m
```

- 输出 `x86_64` → 用下面的 **AMD 链接**
- 输出 `aarch64` / `arm64` → 用下面的 **ARM 链接**

### 第 2 步：下载安装包

**AMD64（x86_64）架构，绝大多数情况用这个：**

```bash
wget -O ~/WorkBuddy.deb "https://copilot.tencent.com/v2/update?platform=workbuddy-linux-x64-deb"
```

**ARM64 架构（如果是树莓派/ARM 开发板才用这个）：**

```bash
wget -O ~/WorkBuddy.deb "https://copilot.tencent.com/v2/update?platform=workbuddy-linux-arm64-deb"
```

> 注意：下载链接带 `?platform=...` 参数，`wget` 直接这样写即可；如果 `wget` 报错，可以换成：
> ```bash
> curl -L -o ~/WorkBuddy.deb "https://copilot.tencent.com/v2/update?platform=workbuddy-linux-x64-deb"
> ```

### 第 3 步：安装

```bash
sudo dpkg -i ~/WorkBuddy.deb
```

### 第 4 步：修复可能缺失的依赖

如果上一步报「依赖问题 / dependency problems」，执行：

```bash
sudo apt install -f
```

### 第 5 步：解决「打不开」的问题（关键，必做）

WorkBuddy 是 Electron 桌面程序，在 Linux 下默认会因为 sandbox 权限问题无法启动，报错类似：

```
FATAL:sandbox/linux/suid/client/setuid_sandbox_host.cc:169
The SUID sandbox helper binary was found, but is not configured correctly.
```

**解决办法（永久生效，推荐）：**

1. 编辑桌面图标配置：

```bash
sudo nano /usr/share/applications/workbuddy.desktop
```

2. 找到这一行：

```
Exec=/opt/WorkBuddy/workbuddy %U
```

3. 把它改成（在 workbuddy 后面加 `--no-sandbox`）：

```
Exec=/opt/WorkBuddy/workbuddy --no-sandbox %U
```

4. 保存退出（`nano` 里按 `Ctrl+O` 回车保存，再按 `Ctrl+X` 退出）。

5. 之后从应用菜单点击 WorkBuddy 图标即可正常启动。

> 如果 `nano` 用不习惯，也可以用 `vim`：
> ```bash
> sudo vim /usr/share/applications/workbuddy.desktop
> ```
> 按 `i` 进入编辑，改完按 `Esc`，输入 `:wq` 回车保存退出。

### 第 6 步：验证启动

```bash
/opt/WorkBuddy/workbuddy --no-sandbox
```

如果能弹出 WorkBuddy 登录窗口，说明安装成功。

### 第 7 步：登录

在登录窗口选择「微信」或「手机号」登录，登录成功后即可开始使用。

---

## 四、验证是否装好（给 AI 的验收标准）

装完后让 AI 检查以下三点，全部满足即成功：

1. `dpkg -l | grep workbuddy` 能查到 workbuddy 包
2. `/opt/WorkBuddy/workbuddy` 这个文件存在
3. 执行 `/opt/WorkBuddy/workbuddy --no-sandbox` 能弹出登录窗口

---

## 五、常见问题（FAQ）

### Q1：下载链接打不开 / 404？
换 `curl -L` 重试，或检查是否联网。

### Q2：dpkg 报依赖错误？
执行 `sudo apt install -f` 后，再 `sudo dpkg -i ~/WorkBuddy.deb`。

### Q3：双击图标还是打不开？
确认第 5 步的 `--no-sandbox` 已经加进 `.desktop` 文件，且保存成功。

### Q4：装的是国产系统（统信 UOS / 银河麒麟）？
到系统自带的应用商店搜索 WorkBuddy 直接安装即可。

---

## 六、附：给其他 AI 的第一句话（直接复制）

> 请帮我在 Ubuntu 上安装 WorkBuddy（腾讯出品的 AI 工作台）。请严格按照以下文档逐条执行，遇到错误不要跳过，先报告再继续。执行时请把每一步的命令和输出都告诉我。
>
> [把上面「三、完整安装步骤」的整段命令贴在这里]
