# SPDX-License-Identifier: LGPL-2.1-or-later
# Read exact independent public EXIF capture fields only. No private tags.
use strict;
use warnings;
use Image::ExifTool;
die "supply public RAW fixtures\n" unless @ARGV;
for my $file (@ARGV) {
    my $e=Image::ExifTool->new;
    $e->Options(Duplicates=>1);
    $e->ExtractInfo($file) or die "extract failed\n";
    print "capture_reference";
    for my $tag(qw(ISO ExposureTime FNumber FocalLength ExposureCompensation LensMake LensModel SensitivityType StandardOutputSensitivity RecommendedExposureIndex ISOSpeed)) {
        my ($key)=grep {
            /^\Q$tag\E(?: \(\d+\))?$/ && $e->GetGroup($_,0) eq "EXIF"
        } $e->GetTagList;
        my $kind=($tag=~/^(ExposureTime|FNumber|FocalLength|ExposureCompensation)$/) ? "Rational" : "Raw";
        my $v=defined $key ? $e->GetValue($key,$kind) : undef;
        print "\t", (defined $v && length($v)?$v:"-");
    }
    print "\n";
}
