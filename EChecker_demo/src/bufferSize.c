
void memcpy_s(void *dest, int destsz, const void *src, int count);

int buffersize_1(){
    char source[] = "Twenty characters!!!";
    char dest[10];
    memcpy_s(dest, 20, source, 20);
    return 0;
}
