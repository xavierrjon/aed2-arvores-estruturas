# Makefile - Trabalho de Algoritmos e Estruturas de Dados II
# Uso:
#   make / make run / make test / make tests / make experiments /
#   make graficos / make coverage / make visualizar / make valgrind / make clean

CC ?= cc
CFLAGS ?= -Wall -Wextra -Wpedantic -std=c11 -O2
CPPFLAGS ?= -Isrc
LDFLAGS ?=
PYTHON ?= python3

# Configuração centralizada dos experimentos (pode ser sobrescrita no make).
EXP_REPETICOES ?= 5
EXP_INTERVALO_S ?= 10

BUILD := build
OBJDIR := $(BUILD)/obj
BINDIR := $(BUILD)
EXPDIR := $(BUILD)/experimentos
COVDIR := $(BUILD)/coverage
COVOBJDIR := $(COVDIR)/obj
VISDIR := visualizacoes
RESULTDIR := experimentos/resultados
RAWDIR := $(RESULTDIR)/brutos
CONSOLIDADIR := $(RESULTDIR)/consolidados
GRAFICODIR := $(RESULTDIR)/graficos

APP := $(BINDIR)/trabalho_arvores
TEST := $(BINDIR)/test_runner
VIS := $(BINDIR)/visualizar
COV_TEST := $(COVDIR)/test_runner

LIB_SRCS := \
	src/binaria.c \
	src/bst.c \
	src/avl.c \
	src/rb.c \
	src/n_aria.c \
	src/btree.c \
	src/conversor.c \
	src/app.c

LIB_OBJS := $(patsubst src/%.c,$(OBJDIR)/%.o,$(LIB_SRCS))
COV_OBJS := $(patsubst src/%.c,$(COVOBJDIR)/%.o,$(LIB_SRCS))

EXP_SRCS := \
	experimentos/scripts/exp_arvores.c \
	experimentos/scripts/exp_btree.c \
	experimentos/scripts/exp_conversao.c \
	experimentos/scripts/exp_aplicacao.c

EXP_BINS := $(patsubst experimentos/scripts/%.c,$(EXPDIR)/%,$(EXP_SRCS))

.PHONY: all run tests test experiments run-experiments consolidate graficos \
	all-experiments coverage visualizar valgrind clean help

all: $(APP)

$(OBJDIR) $(BINDIR) $(EXPDIR) $(COVOBJDIR) $(COVDIR) $(RAWDIR) \
	$(CONSOLIDADIR) $(GRAFICODIR):
	mkdir -p $@

$(OBJDIR)/%.o: src/%.c | $(OBJDIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

$(APP): src/main.c $(LIB_OBJS) | $(BINDIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) src/main.c $(LIB_OBJS) $(LDFLAGS) -o $@

$(TEST): tests/test_runner.c $(LIB_OBJS) | $(BINDIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) tests/test_runner.c $(LIB_OBJS) $(LDFLAGS) -o $@

$(VIS): src/visualizar.c $(LIB_OBJS) | $(BINDIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) src/visualizar.c $(LIB_OBJS) $(LDFLAGS) -o $@

$(EXPDIR)/%: experimentos/scripts/%.c $(LIB_OBJS) | $(EXPDIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIB_OBJS) $(LDFLAGS) -o $@

run: $(APP)
	./$(APP)

tests: $(TEST)

test: $(TEST)
	./$(TEST) tests

# Apenas compila os experimentos; não os executa.
experiments: $(EXP_BINS)
	@echo "Experimentos compilados em $(EXPDIR)/ (não executados)."

# Executa os quatro experimentos com repetições e intervalos reais.
# O intervalo é aplicado dentro de cada programa, fora das regiões cronometradas.
run-experiments: experiments | $(RAWDIR)
	@echo "Executando experimentos: $(EXP_REPETICOES) repetição(ões), intervalo de $(EXP_INTERVALO_S) s"
	EXP_REPETICOES=$(EXP_REPETICOES) EXP_INTERVALO_S=$(EXP_INTERVALO_S) ./$(EXPDIR)/exp_arvores
	EXP_REPETICOES=$(EXP_REPETICOES) EXP_INTERVALO_S=$(EXP_INTERVALO_S) ./$(EXPDIR)/exp_btree
	EXP_REPETICOES=$(EXP_REPETICOES) EXP_INTERVALO_S=$(EXP_INTERVALO_S) ./$(EXPDIR)/exp_conversao
	EXP_REPETICOES=$(EXP_REPETICOES) EXP_INTERVALO_S=$(EXP_INTERVALO_S) ./$(EXPDIR)/exp_aplicacao

# Identifica outliers (IQR), calcula médias/desvios e grava os CSVs consolidados.
consolidate: | $(CONSOLIDADIR)
	$(PYTHON) experimentos/scripts/consolidar_resultados.py --min-execucoes $(EXP_REPETICOES)

# Os gráficos usam exclusivamente os CSVs consolidados.
graficos: consolidate | $(GRAFICODIR)
	$(PYTHON) experimentos/scripts/gerar_graficos.py

# Fluxo completo: compilar, executar, consolidar e gerar gráficos.
all-experiments: experiments
	@echo "=== Fluxo completo dos experimentos ==="
	$(MAKE) run-experiments EXP_REPETICOES=$(EXP_REPETICOES) EXP_INTERVALO_S=$(EXP_INTERVALO_S)
	$(MAKE) graficos EXP_REPETICOES=$(EXP_REPETICOES)

# ---------------------------------------------------------------------------
# Cobertura (compilação separada; não afeta a compilação normal)
# ---------------------------------------------------------------------------
$(COVOBJDIR)/%.o: src/%.c | $(COVOBJDIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) --coverage -O0 -g -c $< -o $@

$(COV_TEST): tests/test_runner.c $(COV_OBJS) | $(COVDIR)
	$(CC) $(CPPFLAGS) $(CFLAGS) --coverage -O0 -g tests/test_runner.c $(COV_OBJS) $(LDFLAGS) -o $@

coverage: $(COV_TEST)
	@rm -f $(COVOBJDIR)/*.gcda $(COVDIR)/*.gcda
	./$(COV_TEST) tests
	@echo ""
	@echo "=== Cobertura por arquivo (gcov) ==="
	@mkdir -p $(COVDIR)
	@gcov -o $(COVOBJDIR) $(LIB_SRCS) | grep -E '(^File|^Lines)' || true
	@mv -f *.gcov $(COVDIR)/ 2>/dev/null || true
	@echo ""
	@if command -v lcov >/dev/null 2>&1; then \
		set -e; \
		echo "Gerando relatório HTML com lcov..."; \
		lcov --capture --directory $(COVOBJDIR) --output-file $(COVDIR)/coverage.info --quiet; \
		lcov --extract $(COVDIR)/coverage.info '*/src/*.c' --output-file $(COVDIR)/coverage.info --quiet; \
		genhtml $(COVDIR)/coverage.info --output-directory $(COVDIR)/html --quiet; \
		echo "Relatório HTML: $(COVDIR)/html/index.html"; \
	else \
		echo "lcov não encontrado; relatórios .gcov gerados em $(COVDIR)/."; \
		echo "Para relatório HTML no Fedora: sudo dnf install lcov"; \
	fi

# ---------------------------------------------------------------------------
# Visualizações (Graphviz)
# ---------------------------------------------------------------------------
visualizar: $(VIS)
	@mkdir -p $(VISDIR)
	./$(VIS) all $(VISDIR)

valgrind: $(TEST)
	@command -v valgrind >/dev/null 2>&1 || { \
		echo "Valgrind não encontrado. Instale-o para verificar vazamentos."; \
		exit 1; \
	}
	valgrind --leak-check=full --show-leak-kinds=all \
		--errors-for-leak-kinds=all --error-exitcode=1 ./$(TEST) tests

clean:
	rm -rf $(BUILD) $(VISDIR)
	rm -f *.gcov *.gcda *.gcno

help:
	@echo "Alvos disponíveis:"
	@echo "  make             compila a aplicação"
	@echo "  make run         executa a aplicação"
	@echo "  make tests       compila os testes"
	@echo "  make test        executa os testes"
	@echo "  make experiments compila os experimentos (sem executá-los)"
	@echo "  make run-experiments executa os 4 experimentos (5 repetições, 10 s)"
	@echo "  make consolidate consolida CSVs brutos e identifica outliers (IQR)"
	@echo "  make graficos    consolida e gera gráficos a partir dos CSVs consolidados"
	@echo "  make all-experiments compila, executa, consolida e gera os gráficos"
	@echo "  make coverage    mede cobertura dos testes (gcov/lcov)"
	@echo "  make visualizar  gera visualizações .dot/.png das estruturas"
	@echo "  make valgrind    executa os testes sob Valgrind"
	@echo "  make clean       remove arquivos gerados"
