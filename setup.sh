#!/bin/sh
set -eu
REPO="https://github.com/realjhen123/shagent"
SRC="$HOME/.shagent/src"
BIN="$HOME/.shagent/bin"
mkdir -p "$SRC"
mkdir -p "$BIN"
cd "$SRC"
git clone $REPO
cd "$SRC/shagent"
"$SRC/shagent/build.sh"
ln -s "$SRC/shagent/build/shagent" "$BIN"
cat >> "$HOME/.shagent/env" << 'EOF'
#!/bin/sh
case ":${PATH}:" in
    *:"$HOME/.shagent/bin":*)
        ;;
    *)
        # Prepending path in case a system-installed rustc needs to be overridden
        export PATH="$HOME/.shagent/bin:$PATH"
        ;;
esac
EOF
line='. "$HOME/.shagent/env"'
grep -qxF "$line" ~/.profile 2>/dev/null || echo "$line" >> ~/.profile
