---
title: Retract idle Nod laser turrets
category: feature
release: 0.3.0
targets:
- type: system
  id: building-animations
  effect: changed
credit: [Light Sync fork contributors]
---

Preplaced and newly built Nod laser turrets start covered. They default to FinalSun facing 64 each time they rise. They retract after 30 game seconds without a target. The cover stays visible until a target brings the turret back up. The laser waits until the turret has fully risen before firing. The turret has double armor while covered, rising or lowering and normal wood armor when fully raised.
