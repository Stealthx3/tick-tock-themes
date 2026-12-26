# Figtree

Ember's text face (`docs/fonts.md`). No distribution Tick-Tock supports packages it (Debian 13, Ubuntu 26.04 and 26.10, Fedora 45), so every package carries these files.

- **From:** https://github.com/erikdkennedy/figtree, tag `v2.0.3`, unchanged.
  - `fonts/ttf/`: the 14 static faces, here in this folder.
  - `fonts/variable/`: the two variable fonts, here in `variable/`.
  - `OFL.txt`: the license.
- **License:** SIL Open Font License 1.1 (`OFL.txt`; also `LICENSES/OFL-1.1.txt`). Copyright 2022 The Figtree Project Authors.
- **Installed:** only the static faces, into `/usr/share/fonts/tick-tock-figtree/` (`TICKTOCK_THEMES_FIGTREE`, on by default), with the license. The variable fonts are kept but not installed: beside the static faces, fontconfig would offer each face twice.
- **Weights:** these files carry correct weights (fontconfig reads Regular 80, Medium 100, SemiBold 180, Bold 200), unlike `fonts-sora`'s.

SHA-256:

```
b44953e5eaed3000adecb744605728b441f761cdeeee5708b51735c26fbd85dd  Figtree-BlackItalic.ttf
667d678b7ced2f9824ede1332134abafb5242567b6add3b0b897bf6bdcff663d  Figtree-Black.ttf
bfc2cd492949b8cf570dfa4bedc4dad0966172af4fa5c41f02f2c4c0b6026514  Figtree-BoldItalic.ttf
2a33fa55aa9411948d2ae776ffa9eaf97d72b8847b34857e7d59d6c8e26c563e  Figtree-Bold.ttf
a4fdfe13ea049cb1d12c2478cb51e480ca067b1711954580a4a54d8c0d3881dc  Figtree-ExtraBoldItalic.ttf
31990321d2ea87d80497fc046eca0b783d1f90c1e577c8511d66a97a80f4234b  Figtree-ExtraBold.ttf
5983a0320ffe6776f3a7b848a3b8eac72706e23121977787490b80ef06599439  Figtree-Italic.ttf
40a120a2799dfedfe1e01baca7ce12433778176d60389f32a594b29dabe15009  Figtree-LightItalic.ttf
1106f4315201909c39a6f6dd40a4ab2ac6b23fea24ded6cfb27118673fa9a05f  Figtree-Light.ttf
e810017a852817c9110a7e585af2734baaf5122bb16982ac1c439d0796722758  Figtree-MediumItalic.ttf
e605259d449b9f0e34dd935abb3d75d4f86759e5b947af6d11d9a7db28c8b3fd  Figtree-Medium.ttf
e6f1cae136bc7ea35fec04ffce4617d5e9137ac8844d6a5df619bcd5368ea4ee  Figtree-Regular.ttf
5c2d5598119324a5d54a61355bbbe3292b7e85f56a6f0815787eb8e250e29517  Figtree-SemiBoldItalic.ttf
a63306f13cbf3864b092672073864b71df0bfd0cfc2e873c9e3e3a6b075eb574  Figtree-SemiBold.ttf
1a7657e21406f424f2d750d647c90dd122bdf401ae693601e1bda8de45a1731b  variable/Figtree-Italic[wght].ttf
6d7fb937ffd4ec82f3030857d910846c0d510eb1a0cb5b23f832a980de39c305  variable/Figtree[wght].ttf
140d37233e7f3ce7313798befa9600893bcceaf41a55fa0fa5ad52f7f657a268  OFL.txt
```
