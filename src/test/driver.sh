script_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
repo_root="$(cd "$script_dir/../.." && pwd)"
shell_bin="$repo_root/bin/main/main"

# edit this line to choose which test to run
cmd_file="$repo_root/src/test/test1.txt"

echo "Running my_shell with command file:"
"$shell_bin" < "$cmd_file"