#!/bin/bash
readonly TARGET_IP="192.168.7.2"
readonly TARGET_PORT="3000"
readonly PROGRAM="serveur"
readonly PROGRAM_PATH="build/serveur"
readonly TARGET_DIR="/home/root"

# Necessary for beginning pattern recognition by VS Code
echo "Deploying on Target"

# Kill gdbserver on target and delete old binary
ssh root@${TARGET_IP} "sh -c '/usr/bin/killall -q gdbserver; rm -f ${TARGET_DIR}/${PROGRAM}; exit 0'"

# Send the program to the Target
scp ${PROGRAM_PATH} root@${TARGET_IP}:${TARGET_DIR}/

# Necessary for ending pattern recognition by VS Code  
echo "Starting gdbserver on Target"

# Start gdbserver on target
ssh -- root@${TARGET_IP} "sh -c 'cd ${TARGET_DIR}; gdbserver localhost:${TARGET_PORT} ./${PROGRAM}'"