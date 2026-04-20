#!/bin/bash
set -e

# Check dependencies
for cmd in wget make gcc; do
    if ! command -v $cmd &>/dev/null; then
        echo "Error: '$cmd' is required but not installed."
        exit 1
    fi
done

# Download and Extract
wget https://basilisk.fr/basilisk/basilisk.tar.gz
tar xzf basilisk.tar.gz

# Build
cd basilisk/src
ln -s config.gcc config
make

# Update .bashrc
BASILISK_PATH="$PWD"

if ! grep -q "export BASILISK=" ~/.bashrc; then
    echo "export BASILISK=$BASILISK_PATH" >>~/.bashrc
    echo 'export PATH=$BASILISK:$PATH' >>~/.bashrc
fi

# Export for current session
export BASILISK="$BASILISK_PATH"
export PATH="$BASILISK:$PATH"

# 5. Cleanup
echo "Basilisk installed. Cleaning up...."
rm basilisk.tar.gz 2>/dev/null || true

# 6. Verify
echo "Verifying installation."
echo
echo
qcc --version

echo "Run 'source ~/.bashrc' or open a new terminal to finish."
