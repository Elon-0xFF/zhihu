# GitHub 全流程：从找 PAT 入口到 push 成功

适用前提：走 **HTTPS** 认证、推**自己的公开仓库**、用 **Fine-grained PAT**。如果你是 SSH 路线或已在别处推成功过， PAT 这步可以跳过。

---

## 一、创建 Fine-grained PAT

### 1. 进入创建页

- **菜单路径**：GitHub 右上角头像 → **Settings** → 左侧菜单**拖到最底部** → **Developer settings** → **Personal access tokens** → **Fine-grained tokens** → **Generate new token**
- **快捷直达**：`https://github.com/settings/personal-access-tokens/new`

> ⚠️ 你之前只看到 SSH keys / GPG keys，是因为 **Developer settings 在 Settings 左侧菜单的最底部**，不是在那个 keys 页面里，往下拖才有。

### 2. 填写表单（照抄即可）

| 字段 | 填什么 |
|---|---|
| **Token name** | 起个能认出的名字，如 `home-pc-push` |
| **Expiration** | 选 **90 天**（别选永久） |
| **Description** | 选填，如“本机推仓库用” |
| **Resource owner** | 选你自己的账号 |
| **Repository access** | 选 **Only select repositories** → 下拉里勾选你要推的那个仓库 |
| **Permissions → Repository permissions → Contents** | 改成 **Read and write** |

> 💡 `Metadata` 会自动带 **Read-only**，不用管。
> 如果改动涉及 `.github/workflows/` 下的文件，得再把 **Workflows** 也设成 **Read and write**，否则 push 被拒。

### 3. 生成并保存

拉到底点 **Generate token** → 立刻复制 `github_pat_...` 开头的字符串。

> 🔑 **这串令牌只显示一次，关掉页面就再也看不到了。** 先粘到记事本备用。

---

## 二、本地操作：clone → 改 → push

### 场景 A：本地还没有这个仓库（首次）

```bash
# 1. 克隆仓库（公开仓库 clone 不用认证）
git clone https://github.com/你的用户名/仓库名.git
cd 仓库名

# 2. 改文件（用编辑器改，或新建文件）

# 3. 提交改动
git add .
git commit -m "说明这次改了啥"

# 4. 推送
git push
```

首次 `push` 时会弹认证框：
- **Username**：填你的 GitHub 用户名
- **Password**：粘贴刚才的 `github_pat_...`（**不是**登录密码，粘贴时屏幕不显示字符，正常）

### 场景 B：本地已有仓库（日常循环）

```bash
git pull            # 先同步远程，避免冲突
# ...改文件...
git add .
git commit -m "说明"
git push
```

---

## 三、让 Git 记住令牌（不用每次贴）

推成功一次后，让凭据管理器存住，之后不再问：

| 系统 | 命令 / 说明 |
|---|---|
| **Windows** | Git for Windows 自带 **Git Credential Manager**，第一次 push 弹窗登录后会记住 |
| **macOS** | `git config --global credential.helper osxkeychain` |
| **Linux** | `git config --global credential.helper store`（明文存 `~/.git-credentials`，仅个人电脑） |

---

## 四、顺手配置提交身份（首次用 Git 必做）

```bash
git config --global user.name "你的GitHub用户名"
git config --global user.email "你绑定GitHub的邮箱"
```

---

## 五、常见坑速查

| 现象 | 原因 / 解决 |
|---|---|
| push 报 401 / 403 | 令牌过期、复制少了字符、或 Contents 权限没给 write |
| push 被拒 non-fast-forward | 远程有本地没有的提交 → 先 `git pull --rebase` 再 `git push` |
| 提示改了 workflows 文件推不动 | PAT 缺 **Workflows: Read and write** 权限 |
| 每次都要输密码 | 没配 credential helper，见第三节 |
| 把令牌写进了代码 / remote URL | **立即**去 GitHub 删掉这个令牌重建，令牌等同密码 |

---

## 六、安全红线

- 🚫 别把 `github_pat_...` 写进代码、别 commit 进仓库、别写进 remote URL
- ✅ 一个用途一个令牌，泄露好定位、好单独吊销
- ✅ 到期就轮换；不用的令牌去 Settings 里删掉

---

**一句话链路**：
```
建 Fine-grained PAT（单仓库 + Contents 读写 + 90天）
   → git clone（公开免认证）
   → 改文件
   → git add . && git commit -m "..."
   → git push（用户名 + 粘 PAT）
   → 配 credential helper 记住
```

建成后先推一次试水，报错就把报错原文贴给我，能直接定位。