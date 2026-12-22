构建项目
	sh scripts/build.sh --tree /data/h30033938/bench-data/gpac-vul/src/gpac-readonly
	
验证verify-one.sh
	sh scripts/verify-one.sh 42531317 --tree /data/h30033938/bench-data/gpac-vul/src/gpac-readonly
	
mock
	python main.py update --source-dir /data/h30033938/bench-data/mock_data/feedback-mock --update-version 12-22 --target-dir  /data/h30033938/bench-data/mock_data/vul-mock --tolerant --agent icode 