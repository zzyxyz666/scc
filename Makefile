build-docs:
	doxygen Doxyfile

docs: build-docs
	python -m http.server -d docs/html

smcc-build:
	make -C src

smcc-clean:
	make -C src clean

smcc-test: smcc-build
	make -C tests/simple
