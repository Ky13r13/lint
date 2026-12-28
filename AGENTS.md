# Lint project review

Use the axioms review instructions in `.codex/agents/axioms.toml` for changes to quantity semantics, the compiler’s type rules, or numerical kernels. The reviewer compares the change with `specifications.md` and reports its effect on the project’s numerical linear algebra goals. Use `make test` for the scalar engine, rational representations, and compiler integration tests.
