  # 任务：用 Python 实现一个 Linux 平台的 HTTP 数据同步服务

  ## 角色与目标
  你是一名资深 Python 后端工程师。请实现一个可在 Linux 服务器上后台长期运行的 HTTP 服务，
  用于"漏洞基准数据"的更新触发与结果文件获取，供外部系统通过 HTTP 调用。

  ## 运行环境
  - 操作系统：Linux，服务以后台方式运行（nohup / systemd 均需支持）。
  - Python 3.8+；第三方依赖尽量少，并在 requirements.txt 中明确列出。
  - 相关目录（相对服务工作目录）：
    - `../feedback`：下载产物存放目录
    - `../bench-data-evo`：数据更新脚本项目目录（内含 main.py）
    - `../vul/latest_data/<repo_name>-vul/payload`：查询结果目录
  - 绝对路径 `/data/h30033938/bench-data/...` 以配置常量/环境变量形式提供，默认值按下文写死，便于以后修改。

  ## 接口设计

  ### 接口1：POST /api/v1/data/update —— 触发数据更新（异步）
  请求 JSON：
  { "repo_name": "xxx", "commit_id": "xxxx", "download_url": "https://..." }

  处理流程：
  1. 参数校验：repo_name、commit_id 做路径安全校验（规则见"通用要求"第 4 条）；download_url 必须以 http:// 或 https:// 开头。
  2. 下载 download_url 到 `../feedback` 目录（下载失败返回结构化错误，不影响服务运行）。
  3. 解压下载的压缩包（自动识别 .zip / .tar.gz / .tgz），将解压出的内容重命名为 MM-DD 格式的目录名
     （取服务器当前日期，如 12-24；若同名目录已存在，直接返回提示）。
  4. 进入 `../bench-data-evo` 目录，异步启动以下命令（不阻塞 HTTP 响应，子进程输出重定向到日志文件）：
     python main.py update --source-dir /data/h30033938/bench-data/feedback --update-version 12-24
     --target-dir /data/h30033938/bench-data/vul --tolerant --agent icode
     --docker-build-arg https_proxy="$https_proxy" --docker-build-arg http_proxy="$http_proxy"
     --docker-build-arg no_proxy="$no_proxy"
     注意：`--update-version` 的值必须与第 3 步生成的目录名一致（示例中的 12-24 仅为示例）；
     三个代理参数取服务进程自身环境变量中的 https_proxy / http_proxy / no_proxy。
  5. 启动前判断该命令是否正在运行（用 pid 文件 + /proc/<pid> 存活检查，或 pgrep -f 匹配命令行关键字）；
     若正在运行，不重复启动，直接返回"已有任务在执行"的成功响应。
  6. 立即返回 HTTP 200，响应体示例：
     { "code": 0, "message": "accepted", "data": { "update_version": "12-24", "already_running": false } }

  ### 接口2：POST /api/v1/data/payload —— 获取漏洞 payload 文件
  请求 JSON：
  { "repo_name": "xxx", "commit_id": "xxxx" }

  处理流程：
  1. 同样的路径安全校验。
  2. 进入 `../vul/latest_data/<repo_name>-vul/payload` 目录，复制 vulnerabilities.json 将副本重命名为
     `<repo_name>_<commit_id>.json`（目标文件已存在则覆盖；vulnerabilities.json 不存在时返回 404 结构化错误）。
  3. 将重命名后的文件 gzip 压缩，以 application/gzip 文件流返回，
     Content-Disposition 带文件名 `<repo_name>_<commit_id>.json.gz`。

  ### 附：GET /healthz —— 健康检查
  返回 {"code": 0, "message": "ok"}，用于启动验证与探活。

  ## 通用要求
  1. 服务可后台启动（提供 nohup 与 systemd 两种启动方式说明），供外部调用。
  2. 所有请求记录访问日志（时间、客户端 IP、方法、路径、参数、耗时、状态码）；
     下载、解压、重命名、命令启动/跳过等关键业务步骤单独记录到运行日志；
     日志按天滚动并保留最近 N 天（N 可配置，默认 14）。
  3. 全局异常捕获：任何未处理异常都返回统一结构 {"code": 非0, "message": "...", "data": null}，
     HTTP 状态码合理（400 参数错误 / 404 资源不存在 / 500 内部错误），保证服务不崩溃、不向外泄露堆栈细节。
  4. repo_name、commit_id 路径安全校验：只允许字母、数字、下划线、中划线、点；
     拒绝包含 `../`、`/`、`\`、`..`、空格或空字节的输入，防止路径穿越；校验失败返回 400。
  5. 并发安全：接口1 的"是否正在运行"判断与启动动作必须加锁（线程锁 + pid 文件），
     避免并发请求重复启动命令。

  ## 交付物
  1. 完整代码（单文件或少量文件均可，含 requirements.txt）。
  2. 目录结构说明（代码文件、日志目录、数据目录的布局）。
  3. 启动 / 停止 / 验证步骤，含 curl 验证示例（接口1、接口2、健康检查各一条）。

  ## 不明确之处
  按以下默认方案实现，并在代码注释中以 `# 假设:` 标注你的假设：
  - Web 框架默认 FastAPI + uvicorn（如你认为 Flask + waitress/gunicorn 更合适也可，但需在注释中说明理由）。
  - MM-DD 版本号取服务器当前日期；跨天重复触发会生成新版本目录。
  - "命令是否正在运行"以 pid 文件 + 进程存活检查为准，服务重启后 pid 文件失效需能自愈。
  - 接口2 按需求执行"重命名"（原 vulnerabilities.json 不保留）；如需保留原文件可改为复制，并在注释中说明。
  - 服务端口默认 8800，可通过环境变量或命令行参数覆盖。