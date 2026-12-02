# 01 — Architecture

## 1. Graph model

`Patch` is a set of nodes and typed connections:

```cpp
struct PatchNode { int id; NodeType type; float x, y; float params[8]; };
struct PatchConnection { int from, fromPort, to, toPort; };
```

- Ports are **audio** or **CV** (gate is a CV). A connection must join matching types.
- An output can fan out; an input accepts one cable.
- Connections that would create a cycle are rejected with a depth-first reachability check.
- A topological order is rebuilt on every change; evaluation follows that order.

## 2. Audio thread

The processor keeps the editable patch on the message thread and publishes an immutable
`std::shared_ptr<const Patch>` to the engine. `processBlock` takes one snapshot per block, so the
graph never changes mid-buffer.

Per sample:

1. Consume MIDI events at their sample positions.
2. Update the monophonic note stack and glide.
3. For each node in topological order, gather its input ports from upstream outputs and process.
4. OUTPUT nodes accumulate into the stereo mix.
5. Apply the master gain from the host parameter.

## 3. Node state

State that must survive graph edits is indexed by node id in a fixed `NodeState[128]` table:

- oscillator phase
- envelope
- filter memory
- delay/reverb buffers
- gate history and smoothing state

When the node type changes, its state is reconfigured on the message thread before the new patch
is published.

## 4. Note handling

`KEY` nodes read a shared monophonic note state: last-note priority, velocity, gate and glide.
Multiple KEY nodes are legal and all output the same performance data. If there is no KEY node,
the graph can still run as a drone (for example with the VCA CV amount at zero).

## 5. Threading and allocation

- All audio buffers are allocated in `prepare()` or when a new patch is published.
- No file I/O, locks or UI calls on the audio thread.
- `ScopedNoDenormals` is active.
- The patch snapshot is swapped atomically; node state is ordinary audio-thread-owned memory.

## 6. State and files

State is a `STATE` ValueTree containing:

- host `PARAMETERS` (master gain)
- the `PATCH` graph
- current patch name

User patches are XML `.acnamod` files in `Documents\ACNA Audio\MODULAR\Patches`.
