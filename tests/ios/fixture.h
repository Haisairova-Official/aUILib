/* Shared Linux/QEMU fixture for locally linked ARM64 Mach-O images.
 * Define API(X) and resolve() in each test client before including this. */
#define DECL(n) static __typeof__(&aui_##n) n;
API(DECL)

static void load(FILE *image, FILE *meta) {
    enum { LIMIT = 1024*1024 };
    char *base = mmap(NULL, LIMIT, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    assert(base != MAP_FAILED);
    unsigned long va, size, off, n, executable = 0;
    char type, name[128];
    while (fscanf(meta, " %c %127s %lu", &type, name, &va) == 3) {
        assert(va < LIMIT-8);
        if (type == 'S') {
            assert(fscanf(meta, " %lu %lu %lu", &size, &off, &n) == 3);
            assert(n <= size && size <= LIMIT-va);
            assert(!fseek(image, off, SEEK_SET) && fread(base+va, 1, n, image) == n);
            if (!strcmp(name, "__TEXT")) { assert(!va); executable = size; }
        } else if (type == 'I') {
            assert(va >= executable);
            *(void **)(base+va) = resolve(name);
        } else {
            assert(type == 'E' && va < executable);
#define ADDRESS(n) if (!strcmp(name, #n)) n = (void *)(base+va);
            API(ADDRESS)
        }
    }
    assert(executable && !mprotect(base, executable, PROT_READ | PROT_EXEC));
#define VALID(n) assert(n);
    API(VALID)
}
