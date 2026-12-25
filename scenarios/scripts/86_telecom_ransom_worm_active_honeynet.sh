#!/usr/bin/env bash
# File: /home/kami/sentinel-stack/scenarios/scripts/86_telecom_ransom_worm_active_honeynet.sh
# Author: Kamran Saberifard, Department of Computer Engineering,
#         Mehr Astan University, Astaneh-ye Ashrafiyeh, Iran
# Option A Real-World Scenario Recipe (86): National Telecom Core Worm Containment & Active Deception Honeynet

SCENARIO_ID="86"
SCENARIO_SLUG="86_telecom_ransom_worm_active_honeynet"
MATRIX_DIR="${MATRIX_ROOT:-/home/kami/sentinel-matrix}"
PROV_PY="${MATRIX_DIR}/tools/provision_option_a_scenarios.py"
ENG_PY="${MATRIX_DIR}/tools/scenario_engine.py"
SSFS_PY="/home/kami/sentinel-fs/python"

DO_UP="false"
DO_DOWN="false"
DO_FORCE=""

for arg in "$@"; do
    case "$arg" in
        --up)    DO_UP="true" ;;
        --down)  DO_DOWN="true" ;;
        --force) DO_FORCE="--force" ;;
    esac
done

if [ "$DO_DOWN" = "true" ]; then
    PYTHONPATH="${SSFS_PY}:${PYTHONPATH:-}" python3 "${ENG_PY}" down --name "${SCENARIO_SLUG}"
    exit $?
fi

if [ -n "$DO_FORCE" ]; then
    PYTHONPATH="${SSFS_PY}:${PYTHONPATH:-}" python3 "${PROV_PY}" --only "${SCENARIO_ID}" --force
else
    PYTHONPATH="${SSFS_PY}:${PYTHONPATH:-}" python3 "${PROV_PY}" --only "${SCENARIO_ID}"
fi
RC=$?
if [ "$RC" -ne 0 ]; then
    exit "$RC"
fi

if [ "$DO_UP" = "true" ]; then
    PYTHONPATH="${SSFS_PY}:${PYTHONPATH:-}" python3 "${ENG_PY}" load "${SCENARIO_SLUG}"
    exit $?
fi

exit 0
