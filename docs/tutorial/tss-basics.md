<!--
(C) 2026 Nokia
SPDX-License-Identifier: GPL-2.0-only
-->

# Basic concepts in Nokia Target SoC Simulator

The Nokia Target SoC Simulator, TSS, is optimized for fast construction, simulation, verification and validation of complete System-on-Chip ICs. To overcome the challenges of System-on-Chip simulation and to bring real improvements to the SoC design workflow, many different methodologies are used together.

Different units can be simulated in different ways and at different abstraction levels, depending on what is being simulated and on the phase of the design effort each team is currently in. Target code such as RISC-V 64 code can run on top of very different models right from the start. Target software development can begin immediately, even before specifications are complete or a single line of RTL code has been written.

Indeed, software work started early can reveal weaknesses in specifications or uncover problems in IP blocks. Early software can be used to test the functionality of IP blocks in all phases of modeling, specification, design and verification. Even an entire IC can (and should!) be validated quite comprehensively, all before RTL work begins.

## The IC design challenge

First and foremost, TSS is meant to accelerate IC design.

Designing any integrated circuit, and especially a System-on-Chip, is a huge undertaking. It involves designing and testing a large number of different IP blocks. These must be combined with processors, memories and peripheral interfaces. A Network-on-Chip, NoC, is often used to route all the data inside a complex IC. The operation of the NoC, the interfaces of all the IP blocks, their functionality, interoperability and compatibility must all be checked. The architecture must be validated: first that everything works, and then that it delivers sufficient performance.

Finally, it needs software. A lot of software. And typically, only by writing, running and testing the target application software do we discover how well or badly the designers have succeeded. Problems surface that sometimes require extensive rethinking of the architecture and expensive redesign and bug fixes. The later bugs are found, the costlier they are to fix.

If we could write the software earlier, if we could test everything earlier — not just isolated units but the whole system, complete with running software — we could really speed up IC design.

## Virtual modeling

This is where virtual modeling comes into the picture. Modeling is the process of creating simplified or easier-to-make constructs that allow us to explore how the "real thing" would work if we chose to make it.

In arts and crafts, you could make cardboard models instead of steelwork. In IC design we use software to simulate hardware. Those simulations, models, can then be tested against known scenario data and user requirements to see whether they work and whether the requirements are met.

Even within virtual modeling there is a multitude of different techniques and simulation methods. Today we use languages such as Matlab, Python, C, C++, SystemC, UML, Verilog, SystemVerilog or VHDL to model and simulate hardware. These have different strengths and weaknesses and are suitable for different kinds of modeling or design work.

In the early phases of design, the focus may be on developing algorithms to see whether the ideas work or need rethinking. In the late phases, the focus may be on determining that data transfers and control signals are all timed properly with regard to their respective clock signals, and that the system can run at sufficient speeds while still working reliably.

In a real design project, the IP blocks may be vastly different and follow different development schedules. Different teams use different modeling languages and techniques in different phases of the project. How can we model such a complex system as a whole? Must we rewrite all the models into a single language to combine them? Must we always wait for the slowest team to finish before we can simulate the whole thing? Must everybody learn a new language?

People and teams also have different personal preferences and skills, so two teams might not choose the same language for the same task. A promising new language for modeling a certain task might also become available, and someone might like to try it. Is the only option to rewrite the entire universe in the new language?

What if we could combine all those different languages and models and get them to work together?

## TSS links different simulation entities

To let designers in different teams go ahead and make progress with their design even though they may be in completely different phases of the work, TSS can bring together many kinds of different simulation entities. Not everything needs to be done at once, not everything needs to be done the same way, and not everything needs to be ready in order for the TSS simulation to be functional and useful.

TSS doesn't even need to be the center of the universe! From your point of view, TSS might just be another model in a system, perhaps simulating an RISC-V 64 subsystem and some other connected components. Or a full-fledged TSS simulation, encompassing everything inside a complex system on chip, might just be one of many SoC models you need in order to simulate a product. Whatever modeling environment you are using or find comfortable, you can keep using it.

TSS simulation entities can be models written in different languages, instruction set simulators or complete virtual machines executing target code, or other programs or data that we need to link together to make a functional, working simulation of a target IC. The picture below shows one possible depiction of such a simulation:

![](./tss-structure.png)

One of the TSS simulation entities is the TSS server. It functions as a link between different models, instruction set simulators, virtual machines and external interfaces.

## Combining different models in TSS

The models attached to the TSS to simulate different parts of the hardware can be quite heterogeneous. In the early phases of design we can combine very different kinds of models just to get an early functional simulation of the whole thing. We can use any models that are available. In later parts of the design, some or most of the models might be rewritten in another language, such as SystemC, to get a more accurate picture of how the target IC works.

The best thing is that the same RISC-V 64 software can be used throughout the project, so even though the models change, the functionality of the system doesn't need to change. Software development can begin right from the start.

Different simulators and models written without knowledge of each other are not inherently compatible. They must have some things in common, or must be made to have some things in common, in order to work together.

To start bringing everything together, we must establish some fundamental concepts that TSS has. TSS is a:

* Target simulator
* Transaction level simulator
* Virtual machine based simulator
* Multiprocessing simulator

Let's find out what each of these means!
