# Contributing

## Workflow

1. Create a feature branch from `main`.
2. Keep changes focused and atomic.
3. Add or update tests for behavior changes.
4. Ensure local build and tests pass.
5. Open a pull request with clear summary and rationale.

## Local Validation

```bash
cmake -S . -B build
cmake --build build --config Debug
ctest --test-dir build -C Debug --output-on-failure
```

## Code Style

- Language standard: C++14
- Namespace: `GRCT`
- Keep public declarations in `include/`
- Keep implementation in `src/`
- Keep tests in `tests/`

## Pull Request Checklist

- [ ] Builds successfully
- [ ] Tests pass
- [ ] New logic is covered by tests
- [ ] Documentation updated if behavior changed
