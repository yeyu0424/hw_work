python语言 FastAPI框架 Web服务

## 接口1 POST /feedback —— 接受反馈数据

请求示例：
```json
{"repo_name":"demo", "tool":"codeinsight", "commit_id":"abc123", "download_url": "https://s3-kp-pek-gen.hics.huawei.com/codedefect/ca_docker/codeinsight/20261215144532-c4bbadde/artifacts.tar.gz"}
```

按以下流程处理：
1.下载后解压到../feedback/<MM-DD>目录下，并在文件夹名后追加"_<tool>_<repo_name>"

## 接口 2：POST /payload —— 获取结果文件包
无参数

按以下流程处理：
1.遍历../vul/latest_data/目录下项目，拷贝项目目录下payload/vulnerabilities.json，到临时目录并重命名为repo_name.json
2.将临时目录打包返回

## 定时任务：每两周启动一次，启动时间为周六凌晨一点

1.按照如下流程合并数据
	1）获取[today - 1 day, today - 14 days]闭区间内14个日期的"MM-DD"日期列表，升序排列
	2）遍历上面14个目录../feedback/<MM-DD>，目录下文件名格式为"<前缀>_<tool>_<repo_name>"，从中获取tool及repo_name信息
	3）以tool+repo_name维度合并数据，结果存放于../feedback/<min(MM-DD)_max(MM-DD)>，合并逻辑如下：
		读取文件<MM-DD>/<前缀>_<tool>_<repo_name>/result.json，answer.defect_list中元素个数为0的话，跳过该文件
		遍历answer.defect_list中元素，合并重复告警，去重维度"file_path+function_name+line"，合并后重新计算answer.total
		将结果写入../feedback/<min(MM-DD)_max(MM-DD)>/<tool>/<repo_name>/result.json
		将<MM-DD>/<前缀>_<tool>_<repo_name>复制到<min(MM-DD)_max(MM-DD)>/<tool>/<repo_name>/<前缀>
		

2. 异步启动验证任务，
以 `../bench-data-evo` 为子进程工作目录，使用服务的 Python 解释器及参数列表启动下列命令。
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



