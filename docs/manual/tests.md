# Proof

Lathe tests itself. The tests are part of the program and run with:

```
lathe --self-test
lathe --self-test --only memory
```

Each test prints `ok` or `FAIL` and its name; a failing test also prints one line per failed expectation. The last line is the count and the time. The exit code is 0 only when every test passed.

## Writing a test

Tests live in `src/proof/<area>_proof/`. A test is a function that takes a `tests::check&` and reports through it:

```cpp
void tests::list_grows_and_keeps_order ( check& report ) {

	stock::list < int32_t > numbers;

	numbers.push ( 7 );
	report.same ( numbers.count ( ), 1, "one item after one push" );

}
```

| Call | Passes when |
| --- | --- |
| `expect ( condition, what )` | The condition is true. |
| `same ( got, wanted, what )` | Two whole numbers, or a text and a string, are equal. The failure line shows both. |
| `close ( got, wanted, slack, what )` | Two real numbers are within `slack`. |

A test name is a sentence about the behavior, in snake_case: `utf8_rejects_bad_bytes`, not `utf8_test_2`.

## Areas

Every area has one function, `tests::<area>_tests ( suite& )`, that adds its tests by name. `src/tests/areas` lists the areas and is regenerated from the folder names, so adding an area never means editing a shared table.

## Leaks

The runner counts live memory blocks before and after each test. A test that leaves blocks behind fails with the number left.
