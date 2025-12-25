# BTSTORE - SQLite B-tree Storage Engine (Standalone)
# Makefile para compilação da biblioteca

# Compilador e flags
CC = gcc
AR = ar
CFLAGS = -Wall -Wextra -O2 -I$(SRC_DIR) -I$(INC_DIR)
CFLAGS += -DSQLITE_OMIT_VIRTUALTABLE
CFLAGS += -DSQLITE_OMIT_TRIGGER
CFLAGS += -DSQLITE_OMIT_COMPLETE
CFLAGS += -DSQLITE_OMIT_DEPRECATED
CFLAGS += -DSQLITE_THREADSAFE=1

# Flags opcionais para debug
ifdef DEBUG
CFLAGS += -g -O0 -DSQLITE_DEBUG
endif

# Diretórios
SRC_DIR = src
INC_DIR = include
TEST_DIR = test
BUILD_DIR = build

# Arquivos fonte do storage engine
SOURCES = \
	$(SRC_DIR)/btree.c \
	$(SRC_DIR)/btmutex.c \
	$(SRC_DIR)/pager.c \
	$(SRC_DIR)/wal.c \
	$(SRC_DIR)/pcache.c \
	$(SRC_DIR)/pcache1.c \
	$(SRC_DIR)/os.c \
	$(SRC_DIR)/os_unix.c \
	$(SRC_DIR)/mutex.c \
	$(SRC_DIR)/mutex_unix.c \
	$(SRC_DIR)/bitvec.c \
	$(SRC_DIR)/hash.c \
	$(SRC_DIR)/util.c \
	$(SRC_DIR)/printf.c \
	$(SRC_DIR)/utf.c \
	$(SRC_DIR)/random.c \
	$(SRC_DIR)/malloc.c \
	$(SRC_DIR)/mem1.c \
	$(SRC_DIR)/memdb.c \
	$(SRC_DIR)/memjournal.c \
	$(SRC_DIR)/fault.c \
	$(SRC_DIR)/global.c \
	$(SRC_DIR)/rowset.c \
	$(SRC_DIR)/status.c \
	$(SRC_DIR)/backup.c \
	$(SRC_DIR)/btstore_stubs.c

# Objetos
OBJECTS = $(SOURCES:$(SRC_DIR)/%.c=$(BUILD_DIR)/%.o)

# Biblioteca
LIBRARY = libbtstore.a

# Executáveis de teste
TEST_BASIC = test_basic
TEST_PERSIST = test_persistence
TEST_DELETE = test_delete
TEST_WAL = test_wal
TEST_STRESS = test_stress

# Libs do sistema
LIBS = -lpthread -ldl -lm

# Regras
.PHONY: all clean test test-all test-persist test-delete test-wal test-stress test-valgrind install

all: $(BUILD_DIR) $(LIBRARY)

$(BUILD_DIR):
	mkdir -p $(BUILD_DIR)

# Compilar objetos
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Criar biblioteca estática
$(LIBRARY): $(OBJECTS)
	$(AR) rcs $@ $^
	@echo "=== Biblioteca $(LIBRARY) criada com sucesso ==="
	@ls -lh $(LIBRARY)

# Compilar e executar teste básico
test: $(LIBRARY)
	$(CC) $(CFLAGS) -o $(TEST_BASIC) $(TEST_DIR)/test_basic.c -L. -lbtstore $(LIBS)
	@echo ""
	@echo "=== Executando teste básico ==="
	@./$(TEST_BASIC)

# Teste de persistência
test-persist: $(LIBRARY)
	$(CC) $(CFLAGS) -o $(TEST_PERSIST) $(TEST_DIR)/test_persistence.c -L. -lbtstore $(LIBS)
	@echo ""
	@echo "=== Executando teste de persistência ==="
	@./$(TEST_PERSIST)

# Teste de delete
test-delete: $(LIBRARY)
	$(CC) $(CFLAGS) -o $(TEST_DELETE) $(TEST_DIR)/test_delete.c -L. -lbtstore $(LIBS)
	@echo ""
	@echo "=== Executando teste de delete ==="
	@./$(TEST_DELETE)

# Teste de WAL
test-wal: $(LIBRARY)
	$(CC) $(CFLAGS) -o $(TEST_WAL) $(TEST_DIR)/test_wal.c -L. -lbtstore $(LIBS)
	@echo ""
	@echo "=== Executando teste de WAL ==="
	@./$(TEST_WAL)

# Teste de stress (100k records)
test-stress: $(LIBRARY)
	$(CC) $(CFLAGS) -o $(TEST_STRESS) $(TEST_DIR)/test_stress.c -L. -lbtstore $(LIBS)
	@echo ""
	@echo "=== Executando teste de stress (100k records) ==="
	@./$(TEST_STRESS)

# Teste com valgrind (memory leak detection)
test-valgrind: $(LIBRARY)
	$(CC) $(CFLAGS) -g -O0 -o $(TEST_BASIC) $(TEST_DIR)/test_basic.c -L. -lbtstore $(LIBS)
	@echo ""
	@echo "=== Executando teste com valgrind ==="
	valgrind --leak-check=full --show-leak-kinds=all --track-origins=yes ./$(TEST_BASIC)

# Executar todos os testes
test-all: $(LIBRARY)
	@echo "========================================"
	@echo "       BTSTORE - Suite de Testes"
	@echo "========================================"
	@echo ""
	@$(MAKE) test
	@echo ""
	@$(MAKE) test-persist
	@echo ""
	@$(MAKE) test-delete
	@echo ""
	@$(MAKE) test-wal
	@echo ""
	@echo "========================================"
	@echo "       Todos os testes concluídos!"
	@echo "========================================"

# Teste com debug
test-debug: CFLAGS += -g -O0
test-debug: clean $(LIBRARY)
	$(CC) $(CFLAGS) -g -o $(TEST_BASIC) $(TEST_DIR)/test_basic.c -L. -lbtstore $(LIBS)
	@echo "=== Executável de teste criado com símbolos de debug ==="

# Limpar
clean:
	rm -rf $(BUILD_DIR)
	rm -f $(LIBRARY)
	rm -f $(TEST_BASIC) $(TEST_PERSIST) $(TEST_DELETE) $(TEST_WAL) $(TEST_STRESS)
	rm -f test.db test.db-journal test.db-wal test.db-shm
	rm -f test_persist.db test_persist.db-journal test_persist.db-wal
	rm -f test_delete.db test_delete.db-journal
	rm -f test_wal.db test_wal.db-journal test_wal.db-wal test_wal.db-shm
	rm -f test_stress.db test_stress.db-journal test_stress.db-wal test_stress.db-shm
	@echo "=== Limpeza concluída ==="

# Instalar (opcional - ajuste PREFIX conforme necessário)
PREFIX ?= /usr/local
install: $(LIBRARY)
	install -d $(PREFIX)/lib
	install -d $(PREFIX)/include/btstore
	install -m 644 $(LIBRARY) $(PREFIX)/lib/
	install -m 644 $(INC_DIR)/btstore.h $(PREFIX)/include/btstore/
	install -m 644 $(SRC_DIR)/sqlite3.h $(PREFIX)/include/btstore/
	install -m 644 $(SRC_DIR)/btree.h $(PREFIX)/include/btstore/
	@echo "=== Instalado em $(PREFIX) ==="

# Mostrar informações
info:
	@echo "BTSTORE - SQLite B-tree Storage Engine"
	@echo ""
	@echo "Comandos disponíveis:"
	@echo "  make          - Compila a biblioteca libbtstore.a"
	@echo "  make test     - Compila e executa o teste básico"
	@echo "  make clean    - Remove arquivos gerados"
	@echo "  make install  - Instala em $(PREFIX)"
	@echo ""
	@echo "Opções:"
	@echo "  DEBUG=1       - Compila com símbolos de debug"
	@echo "  PREFIX=/path  - Define diretório de instalação"

# Dependências (geradas automaticamente se necessário)
-include $(OBJECTS:.o=.d)
