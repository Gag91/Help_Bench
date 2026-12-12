# Help_Bench

Help_Bench is a command-line benchmark tool written in C++.

## Usage

```txt
hbench [options] <command>
hbench -f <filename> [options]
```

Benchmark a command:

```bash
hbench -n 5 -w 1 echo benchmark
hbench --unit s "hm -b --debug"
hbench --unit min "hm -b --debug"
```

Benchmark commands from a file:

```txt
Commands: smoke {
  Command: echo first
  Command: echo second
}

Commands: second-suite {
  echo third
}
```

```bash
hbench -f benchmarks.txt -n 3 -w 1 --csv report.csv --json report.json
```

Named groups are reported as a test suite. A group passes when all its commands
exit successfully, fails if any command returns a non-zero exit code, and is
skipped when a required executable is not available. The file may also use the
unbraced form `Commands: name`; its commands continue until the next named
group. The earlier `Commands { ... }` format remains supported.

Options:

- `-f`, `--file`: read commands from a config file
- `-n`, `--runs`: measured run count
- `-w`, `--warmup`: unmeasured warm-up run count
- `-u`, `--unit`: display timings in `ms`, `s`, or `min` (default: `ms`)
- `--csv`: export a CSV report
- `--json`: export a JSON report
- `-h`, `--help`: show help
- `-l`, `--license`: show license information
- `-v`, `--version`: show version information

The selected unit affects console output only. CSV and JSON reports remain in
milliseconds.

## Build

### Requirements
- C++20 compiler

### HelpMake
```bash
hm -b
```

### Manual
```bash
g++ -std=c++20 -Iinclude src/*.cpp -o hbench.exe
```

## License
MIT License. See `LICENSE` for details.
