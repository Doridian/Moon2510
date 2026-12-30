//! Whole-frame multisampling is opt-in. Both passes share the color target.
use super::model::DEPTH;
use std::ffi::OsStr;
use wgpu::{
    Features, TextureFormat, TextureFormatFeatureFlags as Flags, TextureFormatFeatures,
    TextureUsages,
};

pub(super) fn requested() -> crate::Result<u32> {
    parse(std::env::var_os("MOON_MSAA").as_deref())
}

fn parse(value: Option<&OsStr>) -> crate::Result<u32> {
    match value {
        None => Ok(1),
        Some(v) if v == "1" => Ok(1),
        Some(v) if v == "4" => Ok(4),
        Some(_) => Err("MOON_MSAA must be 1 or 4".into()),
    }
}

pub(super) fn supported(adapter: &wgpu::Adapter, format: TextureFormat, requested: u32) -> u32 {
    samples(format, requested, |f| {
        adapter.get_texture_format_features(f)
    })
}

fn samples(
    color: TextureFormat,
    requested: u32,
    capabilities: impl Fn(TextureFormat) -> TextureFormatFeatures,
) -> u32 {
    // The default device does not enable adapter-specific format features.
    // Check the WebGPU guarantees as well as the hardware's actual limits.
    let supports = |format: TextureFormat, flags| {
        let usable = |f: TextureFormatFeatures| {
            f.allowed_usages.contains(TextureUsages::RENDER_ATTACHMENT) && f.flags.contains(flags)
        };
        format.required_features().is_empty()
            && usable(format.guaranteed_format_features(Features::empty()))
            && usable(capabilities(format))
    };
    if requested == 4
        && supports(color, Flags::MULTISAMPLE_X4 | Flags::MULTISAMPLE_RESOLVE)
        && supports(DEPTH, Flags::MULTISAMPLE_X4)
    {
        4
    } else {
        1
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn only_explicit_four_enables_msaa() -> crate::Result<()> {
        assert_eq!(parse(None)?, 1);
        assert_eq!(parse(Some(OsStr::new("1")))?, 1);
        assert_eq!(parse(Some(OsStr::new("4")))?, 4);
        for bad in ["", "0", "2", "8", "04", "4x", " 4"] {
            assert!(parse(Some(OsStr::new(bad))).is_err());
        }
        Ok(())
    }

    #[test]
    fn both_targets_need_four_samples_but_only_color_needs_resolve() {
        let color = TextureFormat::Bgra8UnormSrgb;
        let caps = |f: TextureFormat| f.guaranteed_format_features(Features::empty());
        assert_eq!(samples(color, 4, caps), 4);
        assert_eq!(samples(TextureFormat::Rgba8Unorm, 4, caps), 4);
        for requested in [1, 2, 8] {
            assert_eq!(samples(color, requested, caps), 1);
        }
        for missing in [color, DEPTH] {
            for usage in [true, false] {
                let limited = |f| {
                    let mut available = caps(f);
                    if f == missing {
                        if usage {
                            available
                                .allowed_usages
                                .remove(TextureUsages::RENDER_ATTACHMENT);
                        } else {
                            available.flags.remove(Flags::MULTISAMPLE_X4);
                        }
                    }
                    available
                };
                assert_eq!(samples(color, 4, limited), 1);
            }
        }
        assert_eq!(
            samples(color, 4, |f| {
                let mut available = caps(f);
                available.flags.remove(Flags::MULTISAMPLE_RESOLVE);
                available
            }),
            1
        );
    }

    #[test]
    fn adapter_extras_do_not_enable_optional_device_features() {
        let generous = |_| TextureFormat::Rgba8Unorm.guaranteed_format_features(Features::empty());
        assert_eq!(samples(TextureFormat::Rg11b10Ufloat, 4, generous), 1);
        assert_eq!(samples(TextureFormat::Rgba8Uint, 4, generous), 1);
    }
}
