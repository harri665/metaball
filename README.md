# Metaball Particle Engine

Real-time particle system that renders a cohesive "gooey" liquid surface using implicit fields and a two-pass shader pipeline.

```
make
./metaball
```


## Controls

| Key | Action |
|-----|--------|
| Mouse drag | Orbit camera |
| Scroll | Zoom in/out |
| T / G | Raise / lower metaball threshold |
| 1-4 | Switch emitter (fountain, ring, explosion, rain) |
| R | Reset particles |
| Space | Pause / resume |
| ESC | Quit |

## How It Works

**Pass 1**  Each particle is sent to the GPU as a point. A geometry shader expands it into a screen-aligned billboard quad. The fragment shader writes a Gaussian energy falloff per particle. All particles blend additively into a floating-point FBO, building up a scalar field — where particles overlap, energy accumulates.

**Pass 2** — A full-screen fragment shader samples the accumulated field and applies a smooth step threshold pixels that are above the threshold are on the inside of the surface; pixels below are no used gotten rid of.  This is what makes nearby particles appear to melt into one other this kidna simulates like a surface tension effects. 

## Things to Note
The geometry shader is the bottleneck at high particle counts. Each point becomes 4 vertices (a quad). At 4096 particles this is comfortable; scaling much higher may need instanced quads instead.
Particle radius scales with lifetime dying particles shrink, which makes the surface appear to evaporate at the edges.

