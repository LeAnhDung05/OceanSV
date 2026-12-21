from geometry import write_library
import jungle
import survivor
import highlands
import explorer
import rainforest
import understory
import monsoon
import ecotopes
import woodland
import valley
import montane
import tropical_extra

library={f'Palm{i}':jungle.palm(i) for i in range(3)}
library["Grass"]=jungle.tuft()
# Advance the original random stream past the v0.2 palm before generating the remaining species.
jungle.palm(1,True)
library.update(Canopy=jungle.canopy(), CanopyFar=jungle.canopy(True),
               Fern=jungle.fern(), Banana=jungle.ginger(False), Heliconia=jungle.ginger(True),
               Boulder=jungle.rock(), Left=survivor.hand(left=True), Right=survivor.hand(),
               Grip=survivor.hand("Axe"), Mallet=survivor.hand("Hammer"), Skewer=survivor.hand("Cooked"),
               Thrust=survivor.pair("Spear"), Hold=survivor.pair("Coconut"), Coconut=survivor.food(True), Cooked=survivor.food(False))
for name in ('Axe','Hammer','Spear'):
    library[name]=survivor.tool(name)
from geometry import rng
rng.seed(85100)
library["Climber"]=jungle.climber()
library.update(Bamboo=highlands.bamboo(), BambooFar=highlands.bamboo(True), Cinnamon=highlands.cinnamon(), CinnamonFar=highlands.cinnamon(True))
library.update(explorer.build())
library["Thicket"]=highlands.thicket()
library.update(ThicketFar=highlands.distant_clump(), BrushFar=highlands.distant_clump(True),
               PalmFar=highlands.coastal_palm())
library.update(rainforest.build())
library.update(understory.build())
library.update(monsoon.build())
library.update(ecotopes.build())
library.update(woodland.build())
library.update(valley.build())
library.update(montane.build())
library.update(tropical_extra.build())
write_library(library)
import fingers
fingers.write()
