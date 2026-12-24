
## 新增接口 POST /feedback —— 接受反馈数据触发数据更新

请求示例：
```json
{"download_url": "https://s3-kp-pek-gen.hics.huawei.com/codedefect/ca_docker/codeinsight/20261215144532-c4bbadde/artifacts.tar.gz"}
```

按以下顺序处理：

1. 校验参数。
	参数格式必须满足示例中的形式才允许下载，

2. 在下载前以非阻塞方式尝试取得全局任务锁。互斥范围覆盖下载、解压、目录发布、脚本启动直至脚本退出。已有任务时立即返回 HTTP 200 和 '任务正在处理中'，不重复下载、不修改目录、不排队。此检查优先于同名目录检查。

3.取得锁后检查目录`../feedback/<MM-DD>`(`MM-DD`按服务器本地日期生成，后续跨午夜也不重新计算)是否存在。
	若已存在，返回 HTTP 200 和 `version_exists`，不覆盖、不再次启动。存在目录不表示上次更新成功。
	若不存在，创建目录，执行后续流程。

4. 在独立临时工作区下载并解压，避免阻塞其他请求和健康检查。按文件内容识别 zip、tar.gz、tgz，不依赖 URL 后缀。
   - 解压只允许普通文件和目录，拒绝绝对路径、路径穿越、符号链接、硬链接、设备文件、重复或冲突路径、空包和损坏的包，不执行包内文件。
   - 若解压结果只有一个顶层目录，取其内容作为版本根目录；否则保留全部顶层条目。完整校验成功后，将整理好的目录原子移入 `../feedback/<MM-DD>`，不得覆盖既有目录。无论成功或失败，都清理本次临时文件。

5. 以 `../bench-data-evo` 为子进程工作目录，使用服务的 Python 解释器及参数列表启动下列命令。
```sh
python3 main.py update \
  --source-dir ../feedback \
  --update-version 12-24 \
  --target-dir ../vul \
  --tolerant --agent icode \
  --docker-build-arg https_proxy="$https_proxy" \
  --docker-build-arg http_proxy="$http_proxy" \
  --docker-build-arg no_proxy="$no_proxy"
```

6.第5步中的任务启动后即返回 HTTP 200，无需等待任务完成



# 任务：用 Python 实现 Linux 平台的 HTTP 数据同步服务

## 目标与边界
你是一名资深 Python 后端工程师。请交付可在 Linux 后台长期运行的 HTTP 服务，供外部系统触发漏洞基准数据更新、获取已有结果文件。复用现有的 bench-data-evo/main.py，不修改其更新逻辑。

- 更新是全局任务，不按仓库或提交分区。接口 1 的 repo_name、commit_id 仅用于校验和日志关联，不传给更新脚本。
- 接口 2 按 repo_name 读取 latest_data 中的结果。commit_id 仅用于命名和日志关联，不用于检索或验证历史版本。调用方不能据此认定文件对应某次提交。
- “异步”仅指更新脚本。下载、解压、发布目录和启动子进程均在接口 1 返回前完成；HTTP 200 不代表脚本执行成功。脚本最终结果通过运行日志查看。

## 运行环境与配置
- Linux，单机部署，支持 nohup 和 systemd。默认使用 Python 3.8+、FastAPI + uvicorn，单 worker、不开启热重载。第三方依赖尽量少，在 requirements.txt 中列出与目标 Python 版本兼容的版本。
- 通过环境变量配置 HOST（默认 127.0.0.1）、PORT（默认 8800）和 DATA_ROOT（默认 /data/h30033938/bench-data）。使用绝对路径，不能依赖启动时的工作目录，也不要在请求处理中修改进程的工作目录。
- 目录布局如下，所有读写路径和脚本参数必须使用同一份配置：
  - `<DATA_ROOT>/feedback`：更新源目录，最终版本目录为 `feedback/<MM-DD>`。
  - `<DATA_ROOT>/bench-data-evo`：已有脚本项目目录，包含 main.py。
  - `<DATA_ROOT>/vul`：更新目标目录，结果位于 `vul/latest_data/<repo_name>-vul/payload`。
  - `<DATA_ROOT>/run`、`<DATA_ROOT>/logs`：服务锁、任务状态和日志目录。临时工作区与 feedback 位于同一文件系统，且不放在脚本扫描的源目录中。
- 启动时检查配置、脚本是否存在及必要权限，按需创建服务管理的目录。配置无效时给出明确的启动错误。使用非 root 账号运行，说明更新脚本所需的额外环境和权限。

## 通用接口约定
1. 两个 POST 接口均接收 `Content-Type: application/json` 的 JSON 对象。示例中的字段均为必填非空字符串，不自动转换类型或去除空白。缺字段、非法 JSON、字段类型或值不合法均返回 400，不使用框架默认的 422 错误体。
2. repo_name、commit_id 分别须完整匹配 `[A-Za-z0-9_.-]{1,100}`，且不得为 `.` 或包含 `..`。所有读写均校验实际路径边界，禁止通过符号链接越界；不得跟随已有目标文件的符号链接写入。
3. 支持通过环境变量 API_TOKEN 配置 Bearer 鉴权；配置后两个 POST 接口均须验证 `Authorization: Bearer <token>`。非回环地址监听时必须配置令牌，对外部署通过 HTTPS 反向代理或等效安全通道访问。健康检查免鉴权。
4. 除文件下载成功外，响应均为 JSON。错误统一为 `{"code": 400, "message": "invalid repo_name", "data": null}`，code 与 HTTP 错误状态码一致，message 简要说明原因。覆盖框架校验、路由错误及未捕获异常，不向调用方泄露堆栈、内部路径、凭据或子进程输出。
5. 错误状态码：400 参数或压缩包无效，401 鉴权失败，404 资源不存在，405 方法不支持，413 超出大小或数量限制，415 请求类型不支持，502 下载上游失败，504 下载超时，500 本地读写、压缩或子进程启动失败。单次请求失败不得导致服务退出。

## 接口 1：POST /api/v1/data/update —— 触发数据更新

请求示例：
```json
{"repo_name": "demo", "commit_id": "abc123", "download_url": "https://artifacts.example.com/data.zip"}
```

按以下顺序处理：

1. 校验参数。解析 download_url，仅接受具有有效主机名的 HTTP/HTTPS 地址，禁止内嵌账号密码。通过配置指定可信下载源（协议、主机、有效端口精确匹配），未配置时禁止下载。默认不跟随重定向，HTTPS 必须校验证书。不要向下载源转发调用方的鉴权头。

2. 在下载前以非阻塞方式尝试取得全局任务锁。互斥范围覆盖下载、解压、目录发布、脚本启动直至脚本退出。已有任务时立即返回 HTTP 200，不重复下载、不修改目录、不排队。此检查优先于同名目录检查。
   - 使用进程内互斥和 Linux 文件锁或等效机制，避免并发请求及多个服务实例重复启动。不得仅依赖“先查 PID 再启动”。
   - 在 run 目录原子记录任务版本、阶段和脚本进程信息。服务重启后，若子进程仍存活则继续防重；校验 PID 对应的进程身份和启动时间，避免 PID 复用造成误判。清理失效状态，不误杀无关进程。

3. 取得锁后按服务器本地日期一次性生成 `MM-DD`（如 `12-24`），后续跨午夜也不重新计算。若 `feedback/<MM-DD>` 已存在，返回 HTTP 200 和 `version_exists`，不覆盖、不再次启动。此规则也适用于往年同名目录；存在目录不表示上次更新成功。

4. 在独立临时工作区下载并解压，避免阻塞其他请求和健康检查。按文件内容识别 zip、tar.gz、tgz，不依赖 URL 后缀。设置可配置的连接、读取和总下载超时、下载字节数、解压后总字节数及条目数上限；按实际读写量执行限制，在部署说明中列出默认值。
   - 解压只允许普通文件和目录，拒绝绝对路径、路径穿越、符号链接、硬链接、设备文件、重复或冲突路径、空包和损坏的包，不执行包内文件。
   - 若解压结果只有一个顶层目录，取其内容作为版本根目录；否则保留全部顶层条目。完整校验成功后，将整理好的目录原子移入 `feedback/<MM-DD>`，不得覆盖既有目录。无论成功或失败，都清理本次临时文件。

5. 以 `<DATA_ROOT>/bench-data-evo` 为子进程工作目录，使用服务的 Python 解释器及参数列表启动下列命令，不拼接 shell 字符串。以下为默认路径和示例日期，实际使用配置路径和第 3 步生成的版本：
```sh
python main.py update \
  --source-dir /data/h30033938/bench-data/feedback \
  --update-version 12-24 \
  --target-dir /data/h30033938/bench-data/vul \
  --tolerant --agent icode \
  --docker-build-arg https_proxy="$https_proxy" \
  --docker-build-arg http_proxy="$http_proxy" \
  --docker-build-arg no_proxy="$no_proxy"
```
   三个代理值取服务进程的同名小写环境变量，未设置时传空字符串。不要把服务的 API_TOKEN 传给脚本。将 stdout、stderr 重定向至受限日志文件，后台回收子进程并记录退出码、耗时和版本。

6. 仅在确认脚本进程已启动后返回 `accepted`。下载或解压失败不得留下正式版本目录；若确定子进程未能启动，回滚本次新发布的目录，允许重试。脚本启动后若以非零码退出，保留版本目录供排查，不自动重跑。在部署说明中给出确认任务已结束、归档失败目录并重新触发的步骤。所有结束路径均需释放任务锁。

HTTP 200 响应示例（三种结果分别对应已启动、已有任务、版本目录已存在）：
```json
{"code": 0, "message": "accepted", "data": {"update_version": "12-24", "already_running": false}}
```
```json
{"code": 0, "message": "already_running", "data": {"update_version": "12-24", "already_running": true}}
```
```json
{"code": 0, "message": "version_exists", "data": {"update_version": "12-24", "already_running": false}}
```
`already_running` 返回正在执行的任务版本，而非当前日期；其余两种返回本次请求生成的版本。

## 接口 2：POST /api/v1/data/payload —— 获取结果文件

请求示例：
```json
{"repo_name": "demo", "commit_id": "abc123"}
```

1. 校验参数后，定位 `<DATA_ROOT>/vul/latest_data/<repo_name>-vul/payload/vulnerabilities.json`。目录或源文件不存在返回 404。仅允许读取实际位于配置的 vul 目录内的普通文件。
2. 保留原文件，复制到同一目录并将副本命名为 `<repo_name>_<commit_id>.json`。先写请求独立的临时文件，再原子替换同名副本。并发请求不得读到彼此的临时文件或半写入的副本。
3. 将本次复制的数据压缩为 gzip，在发送响应头前完成压缩，随后以文件流返回 HTTP 200，不将整个文件读入内存。响应结束、失败或客户端断开后清理临时文件，保留源文件和命名副本。若响应开始后传输失败，终止传输并记录日志，不再追加 JSON。
4. 成功响应头示例（不要额外设置 `Content-Encoding: gzip`）：
```text
Content-Type: application/gzip
Content-Disposition: attachment; filename="demo_abc123.json.gz"
```

## 健康检查：GET /healthz
返回 HTTP 200 和 `{"code": 0, "message": "ok"}`。仅表示 HTTP 服务存活，不代表更新任务成功。下载、解压和脚本执行期间也应及时响应。

## 日志与运维
- 访问日志覆盖所有请求，记录时间、请求 ID、客户端 IP、方法、路径、脱敏参数、耗时和状态码。运行日志关联请求 ID 和版本，记录下载、解压、发布、启动、跳过、退出、回滚、复制、压缩和异常原因。
- 禁止记录鉴权令牌、代理凭据、完整下载 URL 或请求体。访问日志、运行日志及脚本输出均按天滚动，保留天数可配置，默认 14 天。

## 交付物与验收
1. 完整服务代码、requirements.txt、无真实凭据的配置示例和 systemd 单元文件。未明确且不影响接口契约的实现假设，以 `# 假设:` 在相关代码处标注，并在说明中汇总。
2. 部署说明：目录布局、配置项及默认值、依赖安装、nohup 和 systemd 各自的启动/停止/重启/查看日志步骤、运行中任务的重启行为、失败恢复及跨年目录归档方法。说明调用方和反向代理超时应覆盖同步下载与解压阶段。
3. 三个接口各提供一条可执行的 curl 示例，说明鉴权、如何区分三种更新响应、如何确认脚本最终结果，以及如何保存并验证 gzip 文件。
4. 提供可本地运行的自动化测试和运行命令。使用临时数据目录、模拟下载源及替代脚本，不依赖生产数据或真实更新环境。至少验证：
   - 参数、路径、鉴权和下载源校验；非法压缩包、超限、超时及失败清理。
   - 三种压缩格式和两类顶层布局；目录名与脚本参数一致，跨午夜不变。
   - 并发触发只启动一次；运行中优先于同名目录；任务结束后重复触发、失效 PID、服务重启及启动失败回滚。
   - 获取不存在的文件返回 404；重复和并发获取时源文件不变、副本完整，响应头正确，gzip 解压后与源文件字节一致。
   - 更新期间健康检查可用，日志不泄露敏感信息。
