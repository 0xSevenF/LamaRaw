#!/usr/bin/env perl
# SPDX-License-Identifier: LGPL-2.1-or-later
# Independent bounded TIFF/NEF structural observer for recorded 12-bit type-2 modes.
use strict; use warnings;
(@ARGV==11||@ARGV==12||@ARGV==13||@ARGV==14) or die "input note_offset note_length raw_offset raw_length curve_offset width height rows_per_strip be|le note_version [split_row [20|40 [settings_offset]]]\n";
my ($path,$mo,$ml,$ro,$rl,$co,$w,$h,$rows,$end,$version,$split,$minor,$settings)=@ARGV;
$minor="20" unless defined $minor; die "curve minor\n" unless $minor eq "20"||$minor eq "40";
die "settings profile\n" if defined($settings) && ($end ne "le"||$version!=17||$minor ne "40"||$w!=6064||$h!=4040);
$split=0 unless defined $split; die "split bounds\n" unless $split =~ /\A[0-9]+\z/ && $split<$h;
($end eq 'be'||$end eq 'le')&&($version==16||$version==17) or die "profile\n";
open my $f,'<:raw',$path or die "open\n"; my $size=-s $f;
sub get { my($at,$n,$lo,$hi)=@_; die "bounds\n" if $at<$lo||$at>$hi||$n>$hi-$at;seek($f,$at,0) or die "seek\n";my $b;read($f,$b,$n)==$n or die "read\n";return $b; }
sub u16 {unpack($end eq 'be'?'n':'v',$_[0])} sub u32 {unpack($end eq 'be'?'N':'V',$_[0])}
sub table {my($at,$lo,$hi)=@_;my $n=u16(get($at,2,$lo,$hi));die "IFD count\n" unless $n&&$n<=4096;my $span=2+12*$n+4;my $b=get($at,$span,$lo,$hi);my %d;for my $i(0..$n-1){my $e=substr($b,2+12*$i,12);push @{$d{u16(substr($e,0,2))}},[u16(substr($e,2,2)),u32(substr($e,4,4)),substr($e,8,4)]}return(\%d,$span);}
sub one {my($d,$tag)=@_;die "selected tag ambiguity\n" unless exists $d->{$tag}&&@{$d->{$tag}}==1;return $d->{$tag}[0];}
sub scalar_tag {my($d,$tag)=@_;my $e=one($d,$tag);die "scalar\n" unless $e->[1]==1&&($e->[0]==3||$e->[0]==4);return $e->[0]==3?u16(substr($e->[2],0,2)):u32($e->[2]);}
my $magic=$end eq 'be'?"MM\0\x2a":"II\x2a\0";
my $head=get(0,8,0,$size);die "TIFF header\n" unless substr($head,0,4) eq $magic;
die "metadata/entropy overlap\n" unless $mo+$ml<=$ro&&$ro+$rl<=$size;
my ($root)=table(u32(substr($head,4,4)),0,$size);my $sub=one($root,330);die "SubIFD\n" unless $sub->[0]==4&&$sub->[1]>=1&&$sub->[1]<=32;
my $offsets=$sub->[1]==1?$sub->[2]:get(u32($sub->[2]),4*$sub->[1],0,$size);my $found=0;
for my $at(unpack($end eq 'be'?'N*':'V*',$offsets)){my($dir)=table($at,0,$size);next unless exists $dir->{262}&&scalar_tag($dir,262)==32803;if(defined $settings && (scalar_tag($dir,256)!=$w||scalar_tag($dir,257)!=$h)){my($pw,$ph,$po,$pl)=map{scalar_tag($dir,$_)}(256,257,273,279);die "auxiliary CFA bounds\n" unless $pw>0&&$ph>0&&$pw<$w&&$ph<$h&&$pl>0&&$po+$pl<=$size&&($po+$pl<=$mo||$po>=$mo+$ml)&&($po+$pl<=$ro||$po>=$ro+$rl);next;}die "RAW geometry\n" unless scalar_tag($dir,256)==$w&&scalar_tag($dir,257)==$h&&scalar_tag($dir,258)==12&&scalar_tag($dir,259)==34713&&scalar_tag($dir,273)==$ro&&scalar_tag($dir,279)==$rl&&scalar_tag($dir,277)==1&&scalar_tag($dir,278)==$rows&&$rows>=$h;$found++;}die "RAW count\n" unless $found==1;
my($ex)=table(scalar_tag($root,34665),0,$size);my $note=one($ex,37500);die "note\n" unless $note->[0]==7&&$note->[1]==$ml&&u32($note->[2])==$mo;
my $nh=get($mo,18,$mo,$mo+$ml);die "note version/order\n" unless substr($nh,0,14) eq ("Nikon\0\x02".chr($version)."\0\0".$magic);
my $base=$mo+10;my $first=$base+u32(substr($nh,14,4));my($dir,$span)=table($first,$base,$mo+$ml);my $curve=one($dir,0x96);
if(defined $settings){
    my $flag=one($dir,0x51);die "settings flag type or conflict\n" unless !exists $dir->{0x93}&&$flag->[0]==7&&$flag->[1]==24&&$base+u32($flag->[2])==$settings;
    die "settings overlap\n" unless $settings>=$first+$span&&($settings+24<=$co||$co+624<=$settings);
    my $s=get($settings,24,$base,$mo+$ml);die "settings marker flag or precision\n" unless substr($s,0,8) eq "01000400"&&u16(substr($s,10,2))==4&&u16(substr($s,16,2))==12;
    print "settings=$settings/24 marker01000400 nominal12 coded10; ";
}else{my $flag=one($dir,0x93);die "flag\n" unless $flag->[0]==3&&$flag->[1]==1&&u16(substr($flag->[2],0,2))==4;}
die "curve type/size/location\n" unless $curve->[0]==7&&$curve->[1]==624&&$base+u32($curve->[2])==$co&&$co>=$first+$span;
my $c=get($co,624,$base,$mo+$ml);die "curve version/count/split\n" unless substr($c,0,2) eq pack("H*","44".$minor)&&u16(substr($c,10,2))==257&&u16(substr($c,562,2))==$split;
print "bounded classic $end note2/$version; raw=$ro/$rl shape=$w x $h rows_per_strip=$rows; note=$mo/$ml table=$first/$span curve=$co/624 flag4 unique; version44$minor count257 split=$split preds=",join(',',map{u16(substr($c,2+2*$_,2))}0..3),"\n";
