int loopbound_1(int a) {
    int sum = 1;
    for(int i = 0; i < a; i++) {
        sum *= i;
    }
	return sum;
}
