---
title: 从零搭建 · Hexo + Reimu 博客
tags:
  - 建站
  - Hexo
  - GitHub-Pages
created: 2026-12-11
---

# 路线图

八步，从空文件夹到 `用户名.github.io` 能打开。每步给命令和「应该看到什么」，跑不通就停在原地查，别往下叠。

拆解依据见 [[01-逆向拆解-闲云野鸥]]。

## 第 0 步 · 备料

| 要什么 | 怎么装 | 验证 |
| --- | --- | --- |
| Node.js ≥ 18（推荐 20/22） | nvm / 官网 LTS | `node -v` |
| Git | 系统自带或 brew | `git --version` |
| GitHub 账号 | 注册 | 能新建仓库 |

```bash
node -v      # v20.x 或更高
git config --global user.name  "你的名字"
git config --global user.email "你的邮箱"
```

## 第 1 步 · 起骨架

```bash
npm install hexo-cli -g
hexo init my-blog
cd my-blog
npm install
npx hexo server
```

浏览器开 `http://localhost:4000`，看到 Hexo 默认的 landscape 主题和一篇 hello world，骨架就对了。`Ctrl+C` 停掉。

目录已经生成好：`_config.yml`（站点总配置）、`source/_posts/`（文章）、`scaffolds/`（新建文件的模板）、`themes/`（主题）。

## 第 2 步 · 换主题

```bash
npm install hexo-theme-reimu --save
cp node_modules/hexo-theme-reimu/_config.yml _config.reimu.yml
```

打开根目录 `_config.yml`，改一行：

```yaml
theme: reimu
```

`_config.reimu.yml` 是主题的**独立配置文件**，以后只改它，别去 `node_modules` 里改（下次 `npm install` 会被覆盖）。

再跑 `npx hexo server`，应该变成太极 loading + 首页大图的样子。

## 第 3 步 · 补齐主题要的四个文件夹

主题读的是**博客根目录下的 `source/`**，不是主题内部的 `source/`。

```bash
mkdir -p source/_data/avatar source/about source/friend source/images
# 头像放进去（webp 或 png 都行，名字要和配置对得上）
cp ~/Pictures/my-avatar.webp source/_data/avatar/avatar.webp
```

| 路径 | 作用 |
| --- | --- |
| `source/_data/avatar/avatar.webp` | 侧栏头像，配置写 `avatar: "avatar.webp"`，别带路径 |
| `source/images/banner.webp` | 首页大图，配置写 `/images/banner.webp` |
| `source/images/favicon.ico` | 标签页小图标 |
| `source/about/index.md` | 关于页 |
| `source/friend/index.md` + `_data.yml` | 友链页 |
| `source/_data/covers/` + `covers.yml` | 文章封面库 |

友链的 `_data.yml` 就是数组，加一个朋友加四条：

```yaml
- name: D-Sketon
  url: https://d-sketon.github.io/
  desc: 一个车万人
  image: https://d-sketon.github.io/avatar/avatar.webp
```

## 第 4 步 · 改配置（按角色找文件）

| 想改什么 | 改哪个文件 | 关键字段 |
| --- | --- | --- |
| 站名、副标题、作者、语言 | `_config.yml` | `title` / `subtitle` / `author` / `language: zh-CN` |
| 网址、子路径 | `_config.yml` | `url`、`root`（用户主页 `/`，项目页 `/仓库名/`） |
| 首页大图、头像、菜单 | `_config.reimu.yml` | `banner` / `avatar` / `menu` |
| 侧栏组件 | `_config.reimu.yml` | `widgets: [category, tagcloud, recent_posts]` |
| 社交图标 | `_config.reimu.yml` | `social: { github: ..., bilibili: ... }` |
| 每页几篇 | `_config.yml` | `index_generator.per_page` 和 `per_page` |

改完刷新页面就生效，Hexo 会自己重建。看见 `ture` 这种拼写全改成 `true`。

## 第 5 步 · 写第一篇文章

```bash
npx hexo new post "我的第一篇文章"
```

生成 `source/_posts/我的第一篇文章.md`，头顶的 frontmatter：

```yaml
---
title: 我的第一篇文章
date: 2026-12-11 10:00:00
tags: [Hexo, 建站]
categories: 折腾
cover: /covers/first.webp     # 也可以写外链
sticky: true                  # 置顶
---
```

正文就是普通 Markdown。图片有两种放法：

- 外链：`![](https://.../a.png)`
- 本地：`_config.yml` 里 `post_asset_folder: true` 开着，`hexo new` 会顺手建同名文件夹，图丢进去写 `![](a.png)`
- 相对路径 404 就改 `![](./a.png)` 再试，不同 Markdown 渲染器规则不一样；懒人全用外链

## 第 6 步 · 推上 GitHub Pages

**先决定用哪种仓库名**，这决定网址：

| 仓库名 | 网址 | `root` 写 |
| --- | --- | --- |
| `<用户名>.github.io` | `https://<用户名>.github.io/` | `/` |
| 随便什么名字（如 `blog`） | `https://<用户名>.github.io/blog/` | `/blog/` |

然后：

```bash
git init
git add .
git commit -m "init: hexo + reimu"
git branch -M main
git remote add origin git@github.com:<用户名>/<仓库名>.git
git push -u origin main
```

仓库 → Settings → Pages → Source 选 **GitHub Actions**（不是 Deploy from a branch）。

新建 `.github/workflows/deploy.yml`，内容和这个站一样：

```yaml
name: Pages
on:
  push:
    branches: [main]
jobs:
  build:
    runs-on: ubuntu-latest
    steps:
      - uses: actions/checkout@v4
      - uses: actions/setup-node@v4
        with:
          node-version: "20"
      - uses: actions/cache@v4
        with:
          path: node_modules
          key: ${{ runner.OS }}-npm-cache
      - run: npm install
      - run: npm run build
      - uses: actions/upload-pages-artifact@v3
        with:
          path: ./public
  deploy:
    needs: build
    permissions:
      pages: write
      id-token: write
    environment:
      name: github-pages
    runs-on: ubuntu-latest
    steps:
      - uses: actions/deploy-pages@v4
```

推上去，Actions 里等绿勾，两三分钟后网址能打开。

> 另一条路：`npm i hexo-deployer-git`，`_config.yml` 的 `deploy` 写 `type: git, repo: ..., branch: gh-pages`，然后 `npx hexo deploy`。不用 Actions 也能发，但每次发前要在本地 `hexo g`。

## 第 7 步 · 加功能（按需，一次加一个）

**数学公式**

```bash
npm uninstall hexo-renderer-marked --save
npm install @reimujs/hexo-renderer-markdown-it-plus --save
```

`_config.reimu.yml` 里 `math.enable: true`、`math.katex.enable: true`。KaTeX 和 MathJax 只开一个。

**站内搜索**（二选一，别同时开）

- 本地：`generator_search.enable: true`，会生成 `search.xml`，够小站用
- Algolia：`npm i @reimujs/hexo-algoliasearch --save`，根 `_config.yml` 加 `algolia: { appId, apiKey, adminApiKey, indexName }`，跑 `npx hexo algolia`，主题里 `algolia_search.enable: true`

**评论（Gitalk）**

1. 建一个**公开**仓库专门存评论，比如 `gittalkcommity`，Settings 里确认 Issues 开着
2. GitHub → Settings → Developer settings → OAuth Apps → New OAuth App
   Homepage URL 和 Authorization callback URL 都填你的站点地址
3. 拿到 clientID，填进配置：

```yaml
gitalk:
  enable: true
  clientID: Ov23li...        # 只填这个
  # clientSecret: 留空！Gitalk 不需要，公开仓库里等于泄露
  repo: gittalkcommity
  owner: 你的用户名
  admin: ["你的用户名"]
```

**其它开关**：页脚浏览数 `footer.busuanzi: true`；鼠标粒子 `firework.enable`；进场动画 `animation.enable`；顶部进度条 `pace.enable`。

## 第 8 步 · 绑定自己的域名

1. 域名 DNS 加 `CNAME` 记录指向 `<用户名>.github.io`
2. 仓库 Settings → Pages → Custom domain 填域名
3. `source/CNAME` 文件里写一行域名（Hexo 会原样拷进 `public/`，不写的话每次部署都会被清掉）
4. 勾上 Enforce HTTPS

## 报错速查

| 现象 | 原因 | 解决 |
| --- | --- | --- |
| 页面裸 HTML 没样式 | 主题没加载 | 看 `_config.yml` 的 `theme: reimu`、`node_modules/hexo-theme-reimu` 还在不在 |
| 改了配置没反应 | `public/` 是旧的 | `npx hexo clean && npx hexo g` |
| Actions 红叉 | 某个 md 的 `---` 没闭合，或 Node 版本太老 | 本地 `npm run build` 复现，看第一行报错 |
| 网址能开但样式全 404 | `root` 写错 | 用户主页 `/`，项目页 `/仓库名/` |
| 评论框转圈 | OAuth 回调地址和站点地址不一致 | 回 OAuth App 改 callback URL |

## 验收清单

- [ ] `npx hexo server` 本地能开，首页有图、侧栏有头像
- [ ] 写一篇带封面、标签、置顶的文章，列表里正常显示
- [ ] 手机打开网址，侧栏收成汉堡菜单、图片不撑破屏
- [ ] Actions 绿勾，线上地址和本地长得一样
- [ ] 一条评论能发出去、能在仓库 Issues 里看到
- [ ] 搜索框能搜到一篇新文章的标题
