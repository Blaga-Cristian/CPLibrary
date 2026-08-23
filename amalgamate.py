import argparse
import os
import re
import sys


LOCAL_INCLUDE_PATTERN = re.compile(
    r'^\s*#\s*include\s*"([^"\r\n]+)"'
)

PRAGMA_ONCE_PATTERN = re.compile(
    r'^\s*#\s*pragma\s+once\b'
)


def canonical_path(path):
    """Return a normalized absolute path suitable for comparisons."""
    return os.path.normcase(os.path.realpath(path))


def squash(file_name, seen_files):
    """Recursively inline quoted includes into a single source string."""
    file_name = canonical_path(file_name)

    if file_name in seen_files:
        return ""

    if not os.path.isfile(file_name):
        raise FileNotFoundError(f"File not found: {file_name}")

    seen_files.add(file_name)
    output = []

    with open(file_name, "r", encoding="utf-8") as file:
        for line_number, line in enumerate(file, start=1):
            # The seen_files set replaces the effect of #pragma once.
            if PRAGMA_ONCE_PATTERN.match(line):
                continue

            include_match = LOCAL_INCLUDE_PATTERN.match(line)

            if include_match is None:
                output.append(line)
                continue

            included_name = include_match.group(1)

            # Quoted includes are resolved relative to the including file.
            dependency = canonical_path(
                os.path.join(
                    os.path.dirname(file_name),
                    included_name,
                )
            )

            if not os.path.isfile(dependency):
                raise FileNotFoundError(
                    f'{file_name}:{line_number}: '
                    f'cannot resolve include "{included_name}"'
                )

            expanded_dependency = squash(dependency, seen_files)
            output.append(expanded_dependency)

            # Prevent the next line from becoming joined to a header whose
            # final line does not end with a newline.
            if expanded_dependency and not expanded_dependency.endswith("\n"):
                output.append("\n")

    return "".join(output)


def main(argv=None):
    parser = argparse.ArgumentParser(
        description=(
            "Transform a C++ source file and its quoted includes "
            "into a single dependency-free C++ file."
        )
    )

    parser.add_argument(
        "--input-file",
        default="main.cpp",
        help=(
            "The main C++ source file. "
            "Defaults to main.cpp next to this script."
        ),
    )

    parser.add_argument(
        "--output-file",
        default="cbmain.cpp",
        help="The generated output file. Defaults to cbmain.cpp.",
    )

    args = parser.parse_args(argv)

    input_file = canonical_path(args.input_file)
    output_file = canonical_path(args.output_file)

    if input_file == output_file:
        parser.error("The input and output files must be different")

    try:
        seen_files = set()
        amalgamated_source = squash(input_file, seen_files)

        with open(output_file, "w", encoding="utf-8") as file:
            file.write(amalgamated_source)

    except OSError as error:
        print(f"error: {error}", file=sys.stderr)
        return 1

    print(
        f"Created {output_file} "
        f"from {len(seen_files)} source file(s)."
    )

    return 0


if __name__ == "__main__":
    sys.exit(main())
