# Lock, Kill and Permalock

The Gen2 access-control commands protect tag memory, or disable a tag for good. **Several of
them cannot be undone**: a permanent lock, a block permalock and a kill change the tag forever.
Test on spare tags, singulate every command (see [Reading and Writing Tags](09-tag-access.md)),
and ask the user to confirm in your application, as the sample
[06_lock_kill](https://github.com/NordicID/nur_nurapi_micro/blob/master/examples/06_lock_kill/lock_kill.c)
does with `--confirm`.

## Passwords

The password bank holds the kill password (words 0-1) and the access password (words 2-3). A tag
whose access password is 0 enters the secured state as soon as it is singulated, so "secured"
protects nothing until a non-zero access password has been written. Write the passwords with
`NurApiWriteTag()` to bank `NUR_BANK_PASSWD` before locking.

## Lock

Each memory area has a lock state (`enum NUR_LOCKACTION`):

| State | Writable | Password areas readable |
| --- | --- | --- |
| `NUR_LOCK_OPEN` | by anyone | by anyone |
| `NUR_LOCK_SECURED` | only with the access password | only with the access password |
| `NUR_LOCK_PERMAWRITE` | by anyone, and can never be locked (**permanent**) | by anyone |
| `NUR_LOCK_PERMALOCK` | never again (**permanent**) | never again |

`NurApiSetLockRaw()` takes the Gen2 lock payload: two bits per area in `lb.mask` (which areas to
change) and `lb.action` (their new states):

| Area | Bits |
| --- | --- |
| User memory | 0-1 |
| TID | 2-3 |
| EPC | 4-5 |
| Access password | 6-7 |
| Kill password | 8-9 |

```c
static struct NUR_CMD_LOCK_PARAMS lk;

memset(&lk, 0, sizeof(lk));
singulate_by_epc(&lk.flags, &lk.sb, epc, epcLen);
lk.flags |= RW_SEC;                          /* locking needs the secured state */
lk.passwd = accessPassword;                  /* 0 for a tag without one */
lk.lb.mask = 3 << 4;                         /* change the EPC bank ... */
lk.lb.action = NUR_LOCK_SECURED << 4;        /* ... to secured */
rc = NurApiSetLockRaw(hApi, &lk);
```

To protect the passwords themselves, lock the access password area too: otherwise anyone can
read it.

## Kill

`NurApiKillTag()` disables a tag permanently: it never answers again. It needs the tag's non-zero
kill password.

```c
static struct NUR_CMD_KILL_PARAMS kp;

memset(&kp, 0, sizeof(kp));
singulate_by_epc(&kp.flags, &kp.sb, epc, epcLen);
kp.flags |= RW_SEC;
kp.passwd = killPassword;
rc = NurApiKillTag(hApi, &kp);
```

## Block permalock

Block permalock permanently locks blocks of user memory; the block size depends on the tag chip,
and only some chips support it. `NurApiPermalock()` both reads and sets the permalock bits:

- `plb.lock` 0 reads the bits into `hApi->resp->permalock`; 1 locks the blocks set in `plb.wMask`.
- `plb.addr` is the first mask word and `plb.range` the number of mask words (1-255). Each mask
  word covers 16 blocks; its most significant bit is the first block.
- `plb.bank` is normally `NUR_BANK_USER`.

Read the current bits first to see what is already locked. The structure holds up to 255 mask
words (about 600 bytes), so keep it static.
