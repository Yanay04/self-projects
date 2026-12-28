# make: check types and build dist/expenses.html.  make test: also run tests.

.PHONY: all check test

all: check
	node build.ts

check: node_modules
	npx tsc

test: all
	node --test "test/*.test.ts"

node_modules: package-lock.json
	npm ci --ignore-scripts
	touch node_modules
