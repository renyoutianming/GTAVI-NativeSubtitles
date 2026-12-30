GtaNativeSub 更新程序 VERSION
=============================

双击 Update.bat（或文件名为「更新」的那个 bat）。
它会查询 GitHub 上的最新版本、显示本机已安装的版本，下载发布包（约 240 MB），
与 GitHub 公布的 SHA-256 比对校验，然后启动新包的安装向导（先做校验备份，
config.ini 里的设置会保留）。

如果所在网络无法访问 GitHub，请使用代理：

    Update.bat -Proxy http://127.0.0.1:7890

（把 127.0.0.1:7890 换成你的代理软件监听的地址）。不指定 -Proxy 时，
会自动使用 HTTPS_PROXY / HTTP_PROXY / ALL_PROXY 环境变量或 Windows 系统代理。

其他参数：
    -Check          只显示最新版本以及是否有更新
    -DownloadOnly   只下载并校验，之后用 -Apply 安装
    -Apply          安装此前已下载的安装包
    -All            更新本机所有的安装副本
    -Language zh-Hans | en | ja | ko | ru | es | pt-BR | fr | de | it | pl | zh-Hant
