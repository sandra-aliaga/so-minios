# Makefile para compilar los entregables en LaTeX de MiniOS
# Uso:
#   make ejemplo                        -> compila entregables/ejemplo/main.pdf
#   make doc DIR=manual-usuario         -> compila entregables/manual-usuario/main.pdf
#   make clean                          -> elimina artefactos auxiliares de LaTeX

LATEX    ?= pdflatex
TEXFLAGS := -interaction=nonstopmode -halt-on-error
BIBTEX   := bibtex

.PHONY: all ejemplo doc clean

all: ejemplo

ejemplo:
	@$(MAKE) --no-print-directory doc DIR=ejemplo

doc:
	@if [ -z "$(DIR)" ]; then \
		echo "Error: especifica DIR=<carpeta>, por ejemplo: make doc DIR=informe-tecnico"; \
		exit 1; \
	fi
	@if [ ! -f "$(DIR)/main.tex" ]; then \
		echo "Error: no existe $(DIR)/main.tex"; \
		exit 1; \
	fi
	@cd "$(DIR)" && \
		$(LATEX) $(TEXFLAGS) main.tex && \
		if grep -q '\\bibdata' main.aux; then $(BIBTEX) main; fi && \
		$(LATEX) $(TEXFLAGS) main.tex && \
		$(LATEX) $(TEXFLAGS) main.tex
	@echo "PDF generado: entregables/$(DIR)/main.pdf"

clean:
	@find . -maxdepth 2 -type f \( \
		-name '*.aux' -o -name '*.bbl' -o -name '*.blg' -o \
		-name '*.fdb_latexmk' -o -name '*.fls' -o -name '*.listing' -o -name '*.lof' -o \
		-name '*.log' -o -name '*.lot' -o -name '*.out' -o \
		-name '*.toc' -o -name '*.synctex.gz' \
	\) -delete
	@echo "Artefactos temporales de LaTeX eliminados."
