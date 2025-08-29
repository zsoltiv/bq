# bq - (bare bones) jq for bencoded data

`bq` implements a subset of `jq`'s filters
that makes sense for the format (BEP0003 doesn't
define booleans so `has` is left out for instance),
for extracting data from a bencoded file.

At the moment, only `.`, `"KEY"` (must have double quotes) and `[INDEX]` are supported.

## Usage

```sh
bq [<options>] filter [<file>]
```

If no file is specified, `bq` reads from `stdin`.

## Dependencies

- A C99 compiler

## License

GPLv3
