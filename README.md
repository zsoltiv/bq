# bq - (bare bones) jq for bencoded data

## Usage

```sh
bq [<options>] filter [<file>]
```

`bq` implements a subset of `jq`'s filters
that makes sense for the format (BEP0003 doesn't
define booleans so `has` is left out for instance),
for extracting data from a bencoded file.

## Dependencies

- A C99 compiler

## License

GPLv3
