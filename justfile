list:
  just --list

build-lexer:
	python build.py build -p libs/lexer

build-docs:
	doxygen Doxyfile

docs: build-docs
	python -m http.server -d docs/html
