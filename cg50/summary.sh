#!/bin/bash
# Per-file error counts of the last make -k run.
cd "$(dirname "$0")"
ok=0; bad=0
for l in $(find log -name '*.log' | sort); do
  o=obj/${l#log/}; o=${o%.log}.o
  if [ -f "$o" ]; then ok=$((ok+1)); else bad=$((bad+1)); printf "%4d %s\n" "$(grep -c 'error:' $l)" "${l#log/}"; fi
done | sort -rn
echo "compiled: $(find obj -name '*.o' | wc -l)  failed: $(find log -name '*.log' | while read l; do o=obj/${l#log/}; [ -f "${o%.log}.o" ] || echo x; done | wc -l)"
